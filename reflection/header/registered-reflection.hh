#pragma once

#include <memory>
#include <string_view>
#include <vector>

namespace flp {

struct Reflector {
  struct CBase {};

  std::vector<std::shared_ptr<CBase>> components;

  template<typename CType>
  struct Component : CBase {
    struct FBase {};

    template<typename FType>
    struct Field : FBase {
      FType (CType::* ptr);
    };

    std::vector<std::shared_ptr<FBase>> fields;

    template<typename FType>
    Component& field(std::string_view name, FType (CType::* ptr)) & {
      auto fptr = std::make_shared<Field<FType>>();
      fptr->ptr = ptr;
      fields.push_back(fptr);
      return *this;
    }
  };

  template<typename Type>
  Component<Type>& component(std::string_view name) & {
    auto cptr = std::make_shared<Component<Type>>();
    components.push_back(cptr);
    return *cptr;
  }
};

} // namespace flp

// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <typeinfo>
#include <unordered_map>

namespace Flint {

  class State;
  class IWindow;
  class GPURenderer;

  using StateTypeId = std::uint64_t;

  inline StateTypeId hashStateTypeName(std::string_view name) {
    StateTypeId hash = 14695981039346656037ull;

    for (const char character : name) {
      hash ^= static_cast<unsigned char>(character);
      hash *= 1099511628211ull;
    }

    return hash;
  }

  template <typename T>
  StateTypeId stateTypeId() {
    return hashStateTypeName(typeid(T).name());
  }

  struct StateOps {
      StateTypeId typeId;

      std::size_t size;
      std::size_t alignment;

      void (*handleInput)(State *, IWindow &);
      void (*update)(State *, float);
      void (*render)(State *, GPURenderer &, IWindow &);

      void (*onEnter)(State *);
      void (*onExit)(State *);
  };

  template <typename T>
  StateOps makeStateOps() {
    return {
        .typeId = stateTypeId<T>(),
        .size = sizeof(T),
        .alignment = alignof(T),

        .handleInput = [](State   *state,
                          IWindow &window) { static_cast<T *>(state)->T::handleInput(window); },

        .update = [](State *state,
                     float  deltaTime) { static_cast<T *>(state)->T::update(deltaTime); },

        .render = [](State *state, GPURenderer &renderer,
                     IWindow &window) { static_cast<T *>(state)->T::render(renderer, window); },

        .onEnter = [](State *state) { static_cast<T *>(state)->T::onEnter(); },

        .onExit = [](State *state) { static_cast<T *>(state)->T::onExit(); },
    };
  }

  class StateOpsRegistry {
    public:
      void registerOps(StateOps ops) {
        m_operations[ops.typeId] = ops;
      }

      [[nodiscard]] const StateOps *get(StateTypeId typeId) const {
        const auto it = m_operations.find(typeId);

        if (it == m_operations.end()) {
          return nullptr;
        }

        return &it->second;
      }

    private:
      std::unordered_map<StateTypeId, StateOps> m_operations;
  };

}

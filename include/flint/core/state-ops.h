// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

/**
 * @file
 * @brief State type identification and operation table management.
 *
 * Provides the state operation tables and registry used to dispatch
 * state behavior during normal execution and game module hot reloading.
 *
 * @see Flint::StateOps
 * @see Flint::StateOpsRegistry
 * @see Flint::StateManager
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <typeinfo>
#include <unordered_map>
#include <utility>

namespace Flint {

  class State;
  class IWindow;
  class GPURenderer;

  using StateTypeId = std::uint64_t;

  [[nodiscard]] constexpr StateTypeId hashStateTypeName(std::string_view name) {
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
        m_registeredOperations[ops.typeId] = ops;
      }

      void replaceModuleOps(const StateOps *operations, std::size_t count) {
        std::unordered_map<StateTypeId, StateOps> next;
        next.reserve(count);

        for (std::size_t i = 0; i < count; ++i) {
          next[operations[i].typeId] = operations[i];
        }

        m_moduleOperations = std::move(next);
      }

      [[nodiscard]] const StateOps *get(StateTypeId typeId) const {
        if (const auto it = m_moduleOperations.find(typeId); it != m_moduleOperations.end()) {
          return &it->second;
        }

        if (const auto it = m_registeredOperations.find(typeId);
            it != m_registeredOperations.end()) {
          return &it->second;
        }

        return nullptr;
      }

      [[nodiscard]] bool hasModuleOps(StateTypeId typeId) const {
        return m_moduleOperations.contains(typeId);
      }

    private:
      std::unordered_map<StateTypeId, StateOps> m_registeredOperations;
      std::unordered_map<StateTypeId, StateOps> m_moduleOperations;
  };

}

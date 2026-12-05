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

  /** @brief Hash-based identifier for a state type. */
  using StateTypeId = std::uint64_t;

  /**
   * @brief Generate a state type identifier using the 64-bit FNV-1a hash.
   *
   * @param name State type name to hash.
   * @return Hash of the supplied name.
   */
  [[nodiscard]] constexpr StateTypeId hashStateTypeName(std::string_view name) {
    StateTypeId hash = 14695981039346656037ull;

    for (const char character : name) {
      hash ^= static_cast<unsigned char>(character);
      hash *= 1099511628211ull;
    }

    return hash;
  }

  /**
   * @brief Generate an identifier for a state type using its RTTI name.
   *
   * @tparam T State type to identify.
   * @return Hash-based identifier of the state type.
   *
   * @note Identifiers are compiler-dependent and are not intended for
   * persistent storage or cross-toolchain compatibility.
   */
  template <typename T>
  StateTypeId stateTypeId() {
    return hashStateTypeName(typeid(T).name());
  }

  /**
   * @struct StateOps
   * @brief Describes a state type's memory layout and lifecycle operations.
   *
   * Allows the engine to dispatch state behavior through an operation
   * table rather than relying exclusively on virtual dispatch.
   *
   * Size and alignment are used to validate compatibility with existing
   * state instances during game module reload.
   *
   * @warning Matching size and alignment do not guarantee compatible
   * state layouts.
   *
   * @see State
   * @see StateManager
   * @see makeStateOps
   */
  struct StateOps {
      StateTypeId typeId; /**< Identifier of the associated state type. */

      std::size_t size;      /**< State type size in bytes. */
      std::size_t alignment; /**< State type alignment in bytes. */

      void (*handleInput)(State *, IWindow &);           /**< Input handling operation. */
      void (*update)(State *, float);                    /**< Simulation update operation. */
      void (*render)(State *, GPURenderer &, IWindow &); /**< Rendering operation. */

      void (*onEnter)(State *); /**< State entry operation. */
      void (*onExit)(State *);  /**< State exit operation. */
  };

  /**
   * @brief Generate an operation table for a concrete state type.
   *
   * Captures the state type's identifier, size, alignment, and lifecycle
   * operations. Generated callbacks explicitly invoke the concrete type's
   * methods, bypassing virtual dispatch.
   *
   * @tparam T Concrete State-derived type.
   * @return State operation table for the supplied type.
   *
   * @warning Generated operations must only be invoked on compatible
   * instances of T.
   *
   * @see StateOps
   */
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

  /**
   * @class StateOpsRegistry
   * @brief Maintains registered and game module-provided state operations.
   *
   * Module-provided operations take precedence over registered operations
   * when resolving a state type. Registered operations serve as a fallback
   * when no corresponding module operation exists.
   *
   * @warning The registry owns copies of the operation tables, not the
   * libraries containing their callback implementations.
   *
   * @see StateOps
   * @see StateManager
   */
  class StateOpsRegistry {
    public:
      /**
       * @brief Register or replace the registered operations for a state type.
       *
       * @param ops State operation table to register.
       */
      void registerOps(StateOps ops) {
        m_registeredOperations[ops.typeId] = ops;
      }

      /**
       * @brief Replace the entire collection of module-provided operations.
       *
       * Copies the supplied operation tables without modifying registered
       * operations.
       *
       * @param operations Pointer to the source operation table array.
       * @param count Number of entries in the array.
       *
       * @note Passing a count of zero clears all module-provided operations.
       *
       * @warning Does not validate operation compatibility. Previously
       * returned pointers to module operations are invalidated.
       */
      void replaceModuleOps(const StateOps *operations, std::size_t count) {
        std::unordered_map<StateTypeId, StateOps> next;
        next.reserve(count);

        for (std::size_t i = 0; i < count; ++i) {
          next[operations[i].typeId] = operations[i];
        }

        m_moduleOperations = std::move(next);
      }

      /**
       * @brief Resolve state operations by their type identifier.
       *
       * Searches module-provided operations before registered operations.
       *
       * @param typeId Identifier of the state type to query.
       * @return Non-owning pointer to the resolved operations, or nullptr
       * if the identifier is not registered.
       */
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

      /**
       * @brief Check whether module-provided operations exist for a state type.
       *
       * @param typeId Identifier of the state type to query.
       * @return true if module-provided operations exist, false otherwise.
       */
      [[nodiscard]] bool hasModuleOps(StateTypeId typeId) const {
        return m_moduleOperations.contains(typeId);
      }

    private:
      std::unordered_map<StateTypeId, StateOps> m_registeredOperations;
      std::unordered_map<StateTypeId, StateOps> m_moduleOperations;
  };

}

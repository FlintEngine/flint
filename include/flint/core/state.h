// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/core/state-ops.h"
#include "flint/graphics/renderer.h"
#include "flint/window/IWindow.h"

#include <deque>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Flint {

  /**
   * @brief Abstract base for a single game state (scene / screen).
   *
   * Each concrete State owns its own input handling, update logic, and
   * rendering.  States are managed on a stack by StateManager and receive
   * lifecycle callbacks via onEnter() / onExit().
   */
  class State {
    public:
      virtual ~State() = default;
      /**
       * @brief Process raw input events and translate them into state-specific actions.
       *
       * @param window Window providing input state (keyboard, mouse, focus, etc.).
       */
      virtual void handleInput(IWindow &window) = 0;

      /**
       * @brief Advance the simulation logic for this state by @p deltaTime seconds.
       *
       * @param deltaTime Time elapsed since the previous update call.
       */
      virtual void update(float deltaTime) = 0;

      /**
       * @brief Issue all draw calls necessary to visualize this state.
       *
       * @param gpuRenderer Renderer used for submitting GPU work.
       * @param window      Window supplying viewport and swap-chain context.
       */
      virtual void render(GPURenderer &gpuRenderer, IWindow &window) = 0;

      /**
       * @brief Called immediately after this state becomes the top of the stack.
       *
       * Override to (re-)initialize transient state or start animations.
       */
      virtual void onEnter() {
      }

      /**
       * @brief Called when this state is deactivated or removed from the stack.
       *
       * Override to persist data, stop sounds, or clean up transient resources.
       */
      virtual void onExit() {
      }

    protected:
      std::string m_contextName;
  };

  /**
   * @class StateManager
   * @brief Manages a stack of States and applies queued transitions.
   *
   * Transitions are deferred through queueTransition() and executed when
   * applyTransitions() is called, typically once per frame before update/render.
   *
   * State behavior is dispatched through StateOps when available, falling back
   * to virtual dispatch otherwise. Module-provided operations take precedence
   * over registered operations, allowing game module reloads to update state
   * behavior without recreating existing state instances.
   *
   * @see State
   * @see StateOps
   * @see StateOpsRegistry
   */
  class StateManager {
    public:
      StateManager() = default;
      virtual ~StateManager() = default;

      /**
       * @brief Register the default operations for a concrete state type.
       *
       * Registered operations are used when no corresponding module-provided
       * operations are available.
       *
       * @tparam T Concrete State-derived type.
       *
       * @see makeStateOps
       */
      template <typename T>
      void registerStateType() {
        m_stateOpsRegistry.registerOps(makeStateOps<T>());
      }

      /**
       * @brief Dispatch input handling to the active state.
       * @param window Window providing input state.
       */
      FLINT_API void handleInput(IWindow &window);

      /**
       * @brief Advance the simulation of the active state.
       * @param deltaTime Time elapsed since the previous frame, in seconds.
       */
      FLINT_API void update(float deltaTime);

      /**
       * @brief Render the active state.
       * @param renderer Renderer used for submitting GPU work.
       * @param window Window supplying viewport and swap-chain context.
       */
      FLINT_API void render(GPURenderer &renderer, IWindow &window);

      /**
       * @brief Describes the kind of stack operation to perform on transition.
       */
      enum class TransitionType {
        PUSH,    /**< Push a new state on top; current state pauses (onExit). */
        POP,     /**< Remove the top state; the state below resumes (onEnter). */
        REPLACE, /**< Replace the top state with a new one. */
        CLEAR,   /**< Remove all states from the stack. */
        RESET    /**< Remove all states and push a new root state. */
      };

      /**
       * @brief Transition description queued for later application.
       */
      struct PendingTransition {
          TransitionType         type;  /**< Operation to perform on the stack. */
          std::unique_ptr<State> state; /**< Owned state associated with PUSH, REPLACE, or RESET. */
      };

      /**
       * @brief Push a new state onto the stack and activate it.
       *
       * Calls onExit() on the outgoing top (if any) and onEnter() on the new state.
       *
       * @param state State instance to take ownership of and push.
       *
       * @pre The supplied state must not be null.
       */
      FLINT_API void pushState(std::unique_ptr<State> state);

      /**
       * @brief Pop the current state and resume the one beneath.
       *
       * Invokes onExit() on the removed state and onEnter() on the revealed one.
       */
      FLINT_API void popState();

      /**
       * @brief Replace the current state with a new one.
       *
       * Safely exits and removes the old top, then pushes the provided state and enters it.
       *
       * @param state Replacement state; if null, the stack simply loses its top.
       */
      FLINT_API void replaceState(std::unique_ptr<State> state);

      /**
       * @brief Get currently active (top) state.
       *
       * @return Pointer to the top State, or nullptr if the stack is empty.
       */
      [[nodiscard]] FLINT_API State *currentState() const;

      /**
       * @brief Check if there are any states in the stack.
       *
       * @return true if the stack is empty, false otherwise.
       */
      [[nodiscard]] FLINT_API bool empty() const;

      /**
       * @brief Enqueue a state transition for deferred execution.
       *
       * @param type Transition kind (PUSH, POP, REPLACE, CLEAR, or RESET).
       * @param newState State instance to transfer ownership of.
       * Required for PUSH, REPLACE, and RESET.
       *
       * @note Transitions requiring a state are not enqueued if @p newState
       * is null. A warning is logged.
       *
       * @see applyTransitions()
       */
      FLINT_API void queueTransition(TransitionType type, std::unique_ptr<State> newState);

      /**
       * @brief Execute all pending transitions in FIFO order.
       *
       * Should be called once per frame before update() and render().
       * Invokes onExit() on states being removed and onEnter() on states
       * that become the new top.
       */
      FLINT_API void applyTransitions();

      /**
       * @brief Remove all states and discard pending transitions.
       *
       * Invokes onExit() on each state before destroying it.
       */
      FLINT_API void clearStates();

      /**
       * @brief Clear all states and pending transitions, then push a new root state.
       *
       * @param state The new root state.
       *
       * @pre The supplied state must not be null.
       */
      FLINT_API void resetStates(std::unique_ptr<State> state);

      /**
       * @brief Return read-only access to the full state stack.
       *
       * @return Const reference to the underlying state container (bottom to top).
       */
      FLINT_API const std::vector<std::unique_ptr<State>> &getStates() const;

      /**
       * @brief Render all states below @p topState in bottom-up order.
       *
       * Useful for transparent or overlay states that need the state beneath
       * them to be visible.
       *
       * @param gpuRenderer The renderer passed to each state's render call.
       * @param window   Active window passed to each state's render call.
       * @param topState The state to stop at (it is not rendered by this call).
       */
      FLINT_API void renderAllBelow(GPURenderer &gpuRenderer, IWindow &window,
                                    State *topState) const;

      /**
       * @brief Return the state directly below @p top on the stack.
       *
       * @param top The reference state (must be in the stack).
       * @return Pointer to the state below @p top, or nullptr if none exists.
       */
      FLINT_API State *peekBelow(const State *top) const;

      /**
       * @brief Validate a replacement module operation table.
       *
       * Rejects malformed operation tables, duplicate state type identifiers,
       * and operations incompatible with existing or queued state instances.
       *
       * State types currently using module-provided operations must remain
       * available in the replacement table while their instances are live
       * or queued.
       *
       * @param operations Pointer to the candidate operation table.
       * @param count Number of entries in the table.
       * @return true if the table passes validation, false otherwise.
       *
       * @note Does not modify the currently installed operations.
       *
       * @warning Compatibility validation compares state type identifiers,
       * size, and alignment. Changes to state layouts that preserve size
       * and alignment cannot be detected.
       *
       * @see installStateOps()
       */
      FLINT_API bool canInstallStateOps(const StateOps *operations, std::size_t count) const;

      /**
       * @brief Replace the currently installed module-provided state operations.
       *
       * Copies the supplied operation table into the state operation registry
       * without recreating existing or queued state instances.
       *
       * Registered operations remain available as a fallback.
       *
       * @param operations Pointer to the replacement operation table.
       * @param count Number of entries in the table.
       *
       * @pre The operation table must pass canInstallStateOps() validation.
       *
       * @warning Does not perform compatibility validation. Libraries containing
       * installed callback implementations must remain loaded while those
       * callbacks are in use.
       *
       * @see canInstallStateOps()
       * @see StateOpsRegistry
       */
      FLINT_API void installStateOps(const StateOps *operations, std::size_t count);

    private:
      std::vector<std::unique_ptr<State>> m_states;
      std::deque<PendingTransition>       m_transitionQueue;

      std::unordered_set<StateTypeId> collectRequiredTypeIds() const;
      [[nodiscard]] const StateOps   *getStateOps(const State *state) const;

      void dispatchOnEnter(State *state);
      void dispatchOnExit(State *state);
      void dispatchRender(State *state, GPURenderer &renderer, IWindow &window) const;

      StateOpsRegistry m_stateOpsRegistry;

      std::unordered_map<const State *, StateTypeId> m_stateTypes;
  };
}

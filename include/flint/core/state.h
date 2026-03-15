#pragma once
#include <functional>
#include <memory>
#include <queue>
#include <stack>

#include <flint/graphics/renderer.h>
#include <flint/window/IWindow.h>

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
       * @brief Process raw input events for this frame.
       *
       * @param window The active window, used to query input and window state.
       */
      virtual void handleInput(IWindow &window) = 0;

      /**
       *
       * @param deltaTime
       */
      virtual void update(float deltaTime) = 0;
      virtual void render(GPURenderer &gpuRenderer, IWindow &window) = 0;

      /**
       * @brief Called immediately after this state becomes the top of the stack.
       *
       * Override to (re-)initialize transient state or start animations.
       */
      virtual void onEnter() {
      }

      /**
       * @brief Called immediately before this state is removed from the top of the stack.
       *
       * Override to persist data, stop sounds, or clean up transient resources.
       */
      virtual void onExit() {
      }
  };

  /**
   * @brief Manages a stack of States and applies queued transitions.
   *
   * Transitions are deferred: call queueTransition() any time during a frame
   * and the actual push/pop/replace will happen when applyTransitions() is
   * called (typically once per frame before update/render).
   */
  class StateManager {
    public:
      using StatePtr = std::unique_ptr<State>;

      /**
       * @brief Describes the kind of stack operation to perform on transition.
       */
      enum class TransitionType {
        PUSH,   /**< Push a new state on top; current state pauses (onExit). */
        POP,    /**< Remove the top state; the state below resumes (onEnter). */
        REPLACE /**< Replace the top state with a new one. */
      };

      /**
       * @brief Enqueue a state transition to be applied on the next applyTransitions() call.
       *
       * @param type     The transition kind (PUSH, POP, or REPLACE).
       * @param newState The state to push or replace with (ignored for POP).
       */
      void queueTransition(TransitionType type, StatePtr newState = nullptr) {
        m_transitionQueue.emplace(type, std::move(newState));
      }

      /**
       * @brief Execute all pending transitions in FIFO order.
       *
       * Should be called once per frame before update() and render().
       * Invokes onExit() on states being removed and onEnter() on states
       * that become the new top.
       */
      void applyTransitions() {
        while (!m_transitionQueue.empty()) {
          auto [type, newState] = std::move(m_transitionQueue.front());
          m_transitionQueue.pop();

          switch (type) {
            case TransitionType::PUSH:
              if (currentState()) {
                currentState()->onExit();
              }
              m_states.push_back(std::move(newState));
              currentState()->onEnter();
              break;

            case TransitionType::POP:
              if (!m_states.empty()) {
                currentState()->onExit();
                m_states.pop_back();
              }
              if (currentState()) {
                currentState()->onEnter();
              }
              break;

            case TransitionType::REPLACE:
              if (!m_states.empty()) {
                currentState()->onExit();
                m_states.pop_back();
              }
              m_states.push_back(std::move(newState));
              currentState()->onEnter();
              break;
          }
        }
      }

      /**
       * @brief Return a raw pointer to the currently active (top) state.
       *
       * @return Pointer to the top State, or nullptr if the stack is empty.
       */
      State *currentState() const {
        return m_states.empty() ? nullptr : m_states.back().get();
      }

      /**
       * @brief Remove all states from the stack, calling onExit() on each.
       */
      void clearStates() {
        while (!m_states.empty()) {
          currentState()->onExit();
          m_states.pop_back();
        }
      }

      /**
       * @brief Return read-only access to the full state deque.
       *
       * @return Const reference to the underlying state container (bottom to top).
       */
      const std::deque<StatePtr> &getStates() const {
        return m_states;
      }

      /**
       * @brief Render all states below @p topState in bottom-up order.
       *
       * Useful for transparent or overlay states that need the state beneath
       * them to be visible.
       *
       * @param window   Active window passed to each state's render call.
       * @param topState The state to stop at (it is not rendered by this call).
       */
      void renderAllBelow(IWindow &window, State *topState) const {
        for (const auto &state : getStates()) {
          if (state.get() == topState) {
            break;
          }
        }
      }

      /**
       * @brief Return the state directly below @p top on the stack.
       *
       * @param top The reference state (must be in the stack).
       * @return Pointer to the state below @p top, or nullptr if none exists.
       */
      inline State *peekBelow(const State *top) const {
        if (m_states.size() < 2) {
          return nullptr;
        }
        for (std::size_t i = m_states.size(); i-- > 0;) {
          if (m_states[i].get() == top && i != 0) {
            return m_states[i - 1].get();
          }
        }
        return nullptr;
      }

    private:
      std::deque<StatePtr>                            m_states;
      std::queue<std::pair<TransitionType, StatePtr>> m_transitionQueue;
      std::vector<std::unique_ptr<State>>             m_stack;
  };
}
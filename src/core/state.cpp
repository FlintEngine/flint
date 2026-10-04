// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/state.h"

#include <algorithm>
#include <stack>

namespace Flint {

  void StateManager::pushState(std::unique_ptr<State> state) {
    if (currentState()) {
      currentState()->onExit();
    }
    m_states.push_back(std::move(state));
    m_states.back()->onEnter();
  }

  void StateManager::popState() {
    if (!m_states.empty()) {
      currentState()->onExit();
      m_states.pop_back();
    }
    if (currentState()) {
      currentState()->onEnter();
    }
  }

  void StateManager::replaceState(std::unique_ptr<State> state) {
    if (!m_states.empty()) {
      currentState()->onExit();
      m_states.pop_back();
    }
    if (state) {
      m_states.push_back(std::move(state));
      m_states.back()->onEnter();
    }
  }

  bool StateManager::empty() const {
    return m_states.empty();
  }

  State *StateManager::currentState() const {
    if (m_states.empty()) {
      return nullptr;
    }
    return m_states.back().get();
  }

  void StateManager::queueTransition(TransitionType type, std::unique_ptr<State> newState) {
    if ((type == TransitionType::PUSH || type == TransitionType::REPLACE) && !newState) {
      FLINT_ENGINE_WARN("Attempted to queue a push or replace transition with a null state");
      return;
    }
    m_transitionQueue.push_back(PendingTransition{type, std::move(newState)});
  }

  void StateManager::applyTransitions() {
    while (!m_transitionQueue.empty()) {
      PendingTransition transition = std::move(m_transitionQueue.front());
      m_transitionQueue.pop_front();

      switch (transition.type) {
        case TransitionType::PUSH:
          pushState(std::move(transition.state));
          break;

        case TransitionType::POP:
          popState();
          break;

        case TransitionType::REPLACE:
          replaceState(std::move(transition.state));
          break;

        case TransitionType::CLEAR:
          clearStates();
          break;
      }
    }
  }

  void StateManager::clearStates() {
    while (!m_states.empty()) {
      currentState()->onExit();
      m_states.pop_back();
    }
  }

  const std::vector<std::unique_ptr<State>> &StateManager::getStates() const {
    return m_states;
  }

  void StateManager::renderAllBelow(GPURenderer &gpuRenderer, IWindow &window,
                                    State *topState) const {
    if (topState == nullptr) {
      return;
    }

    auto it = std::find_if(
        m_states.begin(), m_states.end(),
        [topState](const std::unique_ptr<State> &state) { return state.get() == topState; });

    if (it == m_states.end()) {
      return;
    }

    for (auto stateIt = m_states.begin(); stateIt != it; ++stateIt) {
      if (*stateIt) {
        (*stateIt)->render(gpuRenderer, window);
      }
    }
  }

  State *StateManager::peekBelow(const State *top) const {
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
}

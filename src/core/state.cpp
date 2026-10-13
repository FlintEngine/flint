// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/state.h"

#include <algorithm>
#include <stack>

namespace Flint {

  const StateOps *StateManager::getStateOps(const State *state) const {
    const auto typeIt = m_stateTypes.find(state);

    if (typeIt == m_stateTypes.end()) {
      return nullptr;
    }

    return m_stateOpsRegistry.get(typeIt->second);
  }

  void StateManager::handleInput(IWindow &window) {
    State *state = currentState();

    if (!state) {
      return;
    }

    if (const auto *ops = getStateOps(state)) {
      ops->handleInput(state, window);
      return;
    }

    state->handleInput(window);
  }

  void StateManager::update(float deltaTime) {
    State *state = currentState();

    if (!state) {
      return;
    }

    if (const auto *ops = getStateOps(state)) {
      ops->update(state, deltaTime);
      return;
    }

    state->update(deltaTime);
  }

  void StateManager::render(GPURenderer &renderer, IWindow &window) {
    State *state = currentState();

    if (!state) {
      return;
    }

    dispatchRender(state, renderer, window);
  }

  void StateManager::pushState(std::unique_ptr<State> state) {
    if (currentState()) {
      dispatchOnExit(currentState());
    }

    State *rawState = state.get();

    m_stateTypes[rawState] = hashStateTypeName(typeid(*rawState).name());

    m_states.push_back(std::move(state));

    dispatchOnEnter(rawState);
  }

  void StateManager::popState() {
    if (!m_states.empty()) {
      State *oldState = currentState();

      dispatchOnExit(oldState);

      m_stateTypes.erase(oldState);
      m_states.pop_back();
    }

    if (currentState()) {
      dispatchOnEnter(currentState());
    }
  }

  void StateManager::replaceState(std::unique_ptr<State> state) {
    if (!m_states.empty()) {
      State *oldState = currentState();

      dispatchOnExit(oldState);

      m_stateTypes.erase(oldState);
      m_states.pop_back();
    }

    if (state) {
      State *rawState = state.get();

      m_stateTypes[rawState] = hashStateTypeName(typeid(*rawState).name());

      m_states.push_back(std::move(state));

      dispatchOnEnter(rawState);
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
    m_transitionQueue.clear();
    while (!m_states.empty()) {
      State *state = currentState();

      dispatchOnExit(state);

      m_stateTypes.erase(state);
      m_states.pop_back();
    }
    m_stateTypes.clear();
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
        dispatchRender(stateIt->get(), gpuRenderer, window);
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

  bool StateManager::canInstallStateOps(const StateOps *operations, std::size_t count) const {
    for (std::size_t i = 0; i < count; ++i) {
      const auto &newOps = operations[i];
      const auto *currentOps = m_stateOpsRegistry.get(newOps.typeId);

      if (!currentOps) {
        continue;
      }

      const bool layoutChanged = currentOps->size != newOps.size ||
                                 currentOps->alignment != newOps.alignment;

      if (!layoutChanged) {
        continue;
      }

      const bool hasLiveInstance = std::any_of(
          m_stateTypes.begin(), m_stateTypes.end(),
          [&](const auto &entry) { return entry.second == newOps.typeId; });

      if (hasLiveInstance) {
        return false;
      }
    }

    return true;
  }

  void StateManager::installStateOps(const StateOps *operations, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
      m_stateOpsRegistry.registerOps(operations[i]);
    }
  }

  void StateManager::dispatchOnEnter(State *state) {
    if (const auto *ops = getStateOps(state)) {
      ops->onEnter(state);
      return;
    }

    state->onEnter();
  }

  void StateManager::dispatchOnExit(State *state) {
    if (const auto *ops = getStateOps(state)) {
      ops->onExit(state);
      return;
    }

    state->onExit();
  }

  void StateManager::dispatchRender(State *state, GPURenderer &renderer, IWindow &window) const {
    if (const auto *ops = getStateOps(state)) {
      ops->render(state, renderer, window);
      return;
    }

    state->render(renderer, window);
  }

}

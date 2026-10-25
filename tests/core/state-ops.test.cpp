// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/state.h"

#include <array>

#include <doctest.h>

namespace {
  void noopInput(Flint::State *, Flint::IWindow &) {
  }

  void noopUpdate(Flint::State *, float) {
  }

  void noopRender(Flint::State *, Flint::GPURenderer &, Flint::IWindow &) {
  }

  void noopState(Flint::State *) {
  }

  Flint::StateOps makeValidOps(Flint::StateTypeId typeId) {
    return {
        .typeId = typeId,
        .size = 64,
        .alignment = 8,
        .handleInput = noopInput,
        .update = noopUpdate,
        .render = noopRender,
        .onEnter = noopState,
        .onExit = noopState,
    };
  }

  struct DummyState : Flint::State {
      void handleInput(Flint::IWindow &) override {
      }

      void update(float) override {
      }

      void render(Flint::GPURenderer &, Flint::IWindow &) override {
      }
  };

  struct QueueOnEnterState : Flint::State {
      explicit QueueOnEnterState(Flint::StateManager &manager)
        : manager(manager) {
      }

      void handleInput(Flint::IWindow &) override {
      }

      void update(float) override {
      }

      void render(Flint::GPURenderer &, Flint::IWindow &) override {
      }

      void onEnter() override {
        manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                                std::make_unique<DummyState>());
      }

      Flint::StateManager &manager;
  };
}

TEST_CASE("canInstallStateOps accepts a valid table") {
  Flint::StateManager manager;
  const std::array    ops{makeValidOps(1), makeValidOps(2)};

  CHECK(manager.canInstallStateOps(ops.data(), ops.size()));
}

TEST_CASE("canInstallStateOps accepts an empty table") {
  Flint::StateManager manager;

  CHECK(manager.canInstallStateOps(nullptr, 0));
}

TEST_CASE("canInstallStateOps rejects a null table with a nonzero count") {
  Flint::StateManager manager;

  CHECK_FALSE(manager.canInstallStateOps(nullptr, 1));
}

TEST_CASE("canInstallStateOps rejects null callbacks") {
  Flint::StateManager manager;

  SUBCASE("handleInput") {
    auto ops = makeValidOps(1);
    ops.handleInput = nullptr;
    CHECK_FALSE(manager.canInstallStateOps(&ops, 1));
  }
  SUBCASE("update") {
    auto ops = makeValidOps(1);
    ops.update = nullptr;
    CHECK_FALSE(manager.canInstallStateOps(&ops, 1));
  }
  SUBCASE("render") {
    auto ops = makeValidOps(1);
    ops.render = nullptr;
    CHECK_FALSE(manager.canInstallStateOps(&ops, 1));
  }
  SUBCASE("onEnter") {
    auto ops = makeValidOps(1);
    ops.onEnter = nullptr;
    CHECK_FALSE(manager.canInstallStateOps(&ops, 1));
  }
  SUBCASE("onExit") {
    auto ops = makeValidOps(1);
    ops.onExit = nullptr;
    CHECK_FALSE(manager.canInstallStateOps(&ops, 1));
  }
}

TEST_CASE("canInstallStateOps rejects duplicate type ids") {
  Flint::StateManager manager;
  const std::array    ops{makeValidOps(7), makeValidOps(8), makeValidOps(7)};

  CHECK_FALSE(manager.canInstallStateOps(ops.data(), ops.size()));
}

TEST_CASE("a size or alignment change is allowed when no instance is live") {
  Flint::StateManager manager;

  const auto original = makeValidOps(1);
  manager.installStateOps(&original, 1);

  auto changed = makeValidOps(1);
  changed.alignment = 16;

  CHECK(manager.canInstallStateOps(&changed, 1));
}

TEST_CASE("a size or alignment change is rejected while an instance is live") {
  Flint::StateManager manager;

  auto ops = makeValidOps(Flint::stateTypeId<DummyState>());
  manager.installStateOps(&ops, 1);
  manager.pushState(std::make_unique<DummyState>());

  auto changed = ops;
  changed.size += 8;

  CHECK_FALSE(manager.canInstallStateOps(&changed, 1));
}

TEST_CASE("a queued state's type must survive a reload") {
  Flint::StateManager manager;

  const auto gen1 = makeValidOps(Flint::stateTypeId<DummyState>());
  manager.installStateOps(&gen1, 1);
  manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                          std::make_unique<DummyState>());

  const auto unrelated = makeValidOps(12345);  // gen 2 drops DummyState
  CHECK_FALSE(manager.canInstallStateOps(&unrelated, 1));
}

TEST_CASE("a live state's type must survive a reload") {
  Flint::StateManager manager;

  const auto gen1 = makeValidOps(Flint::stateTypeId<DummyState>());
  manager.installStateOps(&gen1, 1);

  manager.pushState(std::make_unique<DummyState>());

  const auto unrelated = makeValidOps(12345);

  CHECK_FALSE(manager.canInstallStateOps(&unrelated, 1));
}

TEST_CASE("replacing module operations removes stale module types") {
  Flint::StateOpsRegistry registry;

  const std::array gen1{
      makeValidOps(1),
      makeValidOps(2),
  };

  registry.replaceModuleOps(gen1.data(), gen1.size());

  CHECK(registry.hasModuleOps(1));
  CHECK(registry.hasModuleOps(2));

  const auto gen2 = makeValidOps(1);
  registry.replaceModuleOps(&gen2, 1);

  CHECK(registry.hasModuleOps(1));
  CHECK_FALSE(registry.hasModuleOps(2));
}

TEST_CASE("replacing module operations preserves permanent operations") {
  Flint::StateOpsRegistry registry;

  const auto permanent = makeValidOps(100);
  registry.registerOps(permanent);

  const std::array gen1{
      makeValidOps(1),
      makeValidOps(2),
  };

  registry.replaceModuleOps(gen1.data(), gen1.size());

  const auto gen2 = makeValidOps(1);
  registry.replaceModuleOps(&gen2, 1);

  CHECK(registry.get(100) != nullptr);
  CHECK(registry.get(1) != nullptr);
  CHECK(registry.get(2) == nullptr);
}

TEST_CASE("module operations override permanent operations and fall back when removed") {
  Flint::StateOpsRegistry registry;

  auto permanent = makeValidOps(1);
  permanent.size = 64;
  registry.registerOps(permanent);

  auto module = makeValidOps(1);
  module.size = 128;
  registry.replaceModuleOps(&module, 1);

  REQUIRE(registry.get(1) != nullptr);
  CHECK(registry.get(1)->size == 128);

  registry.replaceModuleOps(nullptr, 0);

  REQUIRE(registry.get(1) != nullptr);
  CHECK(registry.get(1)->size == 64);
}

TEST_CASE("module operations cannot incompatibly override a live registered state") {
  Flint::StateManager manager;

  manager.registerStateType<DummyState>();
  manager.pushState(std::make_unique<DummyState>());

  auto incoming = makeValidOps(Flint::stateTypeId<DummyState>());
  incoming.size = sizeof(DummyState) + 8;

  CHECK_FALSE(manager.canInstallStateOps(&incoming, 1));
}

TEST_CASE("module operations cannot incompatibly override a queued registered state") {
  Flint::StateManager manager;

  manager.registerStateType<DummyState>();

  manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                          std::make_unique<DummyState>());

  auto incoming = makeValidOps(Flint::stateTypeId<DummyState>());
  incoming.size = sizeof(DummyState) + 8;

  CHECK_FALSE(manager.canInstallStateOps(&incoming, 1));
}

TEST_CASE("reset removes the entire stack and installs a new root state") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<DummyState>());
  manager.pushState(std::make_unique<DummyState>());

  auto  newRoot = std::make_unique<DummyState>();
  auto *expectedRoot = newRoot.get();

  manager.queueTransition(Flint::StateManager::TransitionType::RESET, std::move(newRoot));

  manager.applyTransitions();

  CHECK(manager.getStates().size() == 1);
  CHECK(manager.currentState() == expectedRoot);
}

TEST_CASE("a queued reset state's type participates in module compatibility checks") {
  Flint::StateManager manager;

  manager.registerStateType<DummyState>();

  manager.queueTransition(Flint::StateManager::TransitionType::RESET,
                          std::make_unique<DummyState>());

  auto incoming = makeValidOps(Flint::stateTypeId<DummyState>());
  incoming.size = sizeof(DummyState) + 8;

  CHECK_FALSE(manager.canInstallStateOps(&incoming, 1));
}

namespace {
  struct QueueOnExitState : Flint::State {
      explicit QueueOnExitState(Flint::StateManager &manager)
        : manager(manager) {
      }

      void handleInput(Flint::IWindow &) override {
      }

      void update(float) override {
      }

      void render(Flint::GPURenderer &, Flint::IWindow &) override {
      }

      void onExit() override {
        manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                                std::make_unique<DummyState>());
      }

      Flint::StateManager &manager;
  };
}

TEST_CASE("clearStates discards transitions queued during onExit") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<QueueOnExitState>(manager));

  manager.clearStates();

  CHECK(manager.empty());

  manager.applyTransitions();

  CHECK(manager.empty());
}

TEST_CASE("CLEAR preserves transitions already queued behind it") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<DummyState>());

  auto  newRoot = std::make_unique<DummyState>();
  auto *expectedRoot = newRoot.get();

  manager.queueTransition(Flint::StateManager::TransitionType::CLEAR, nullptr);

  manager.queueTransition(Flint::StateManager::TransitionType::PUSH, std::move(newRoot));

  manager.applyTransitions();

  CHECK(manager.getStates().size() == 1);
  CHECK(manager.currentState() == expectedRoot);
}

TEST_CASE("RESET preserves transitions already queued behind it") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<DummyState>());

  auto newRoot = std::make_unique<DummyState>();
  auto overlay = std::make_unique<DummyState>();

  auto *expectedRoot = newRoot.get();
  auto *expectedOverlay = overlay.get();

  manager.queueTransition(Flint::StateManager::TransitionType::RESET, std::move(newRoot));

  manager.queueTransition(Flint::StateManager::TransitionType::PUSH, std::move(overlay));

  manager.applyTransitions();

  REQUIRE(manager.getStates().size() == 2);

  CHECK(manager.getStates()[0].get() == expectedRoot);
  CHECK(manager.getStates()[1].get() == expectedOverlay);
  CHECK(manager.currentState() == expectedOverlay);
}

TEST_CASE("CLEAR preserves existing transitions but discards transitions queued during onExit") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<QueueOnExitState>(manager));

  auto  expected = std::make_unique<DummyState>();
  auto *expectedState = expected.get();

  manager.queueTransition(Flint::StateManager::TransitionType::CLEAR, nullptr);

  manager.queueTransition(Flint::StateManager::TransitionType::PUSH, std::move(expected));

  manager.applyTransitions();
  REQUIRE(manager.getStates().size() == 1);
  CHECK(manager.currentState() == expectedState);
}

TEST_CASE("RESET preserves transitions queued by the new root during onEnter") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<DummyState>());

  auto  newRoot = std::make_unique<QueueOnEnterState>(manager);
  auto *expectedRoot = newRoot.get();

  manager.queueTransition(Flint::StateManager::TransitionType::RESET, std::move(newRoot));

  manager.applyTransitions();

  REQUIRE(manager.getStates().size() == 2);

  CHECK(manager.getStates()[0].get() == expectedRoot);
  CHECK(manager.currentState() != expectedRoot);
}

namespace {
  struct TaggedState : Flint::State {
      explicit TaggedState(int id)
        : id(id) {
      }

      void handleInput(Flint::IWindow &) override {
      }

      void update(float) override {
      }

      void render(Flint::GPURenderer &, Flint::IWindow &) override {
      }

      int id;
  };

  struct QueueTaggedOnEnterState : Flint::State {
      explicit QueueTaggedOnEnterState(Flint::StateManager &manager)
        : manager(manager) {
      }

      void handleInput(Flint::IWindow &) override {
      }

      void update(float) override {
      }

      void render(Flint::GPURenderer &, Flint::IWindow &) override {
      }

      void onEnter() override {
        manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                                std::make_unique<TaggedState>(2));
      }

      Flint::StateManager &manager;
  };
}

TEST_CASE("RESET preserves FIFO order before transitions queued by new root") {
  Flint::StateManager manager;

  manager.pushState(std::make_unique<DummyState>());

  manager.queueTransition(Flint::StateManager::TransitionType::RESET,
                          std::make_unique<QueueTaggedOnEnterState>(manager));

  manager.queueTransition(Flint::StateManager::TransitionType::PUSH,
                          std::make_unique<TaggedState>(1));

  manager.applyTransitions();

  REQUIRE(manager.getStates().size() == 3);

  const auto *first = dynamic_cast<TaggedState *>(manager.getStates()[1].get());

  const auto *second = dynamic_cast<TaggedState *>(manager.getStates()[2].get());

  REQUIRE(first != nullptr);
  REQUIRE(second != nullptr);

  CHECK(first->id == 1);
  CHECK(second->id == 2);
}

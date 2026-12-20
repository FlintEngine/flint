// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

#include <memory>
#include <string_view>

#include <flint/core/application.h>

namespace {
  class ExampleState final : public Flint::State {
    public:
      ExampleState(bool validate, int &renderedFrames)
        : m_validate(validate),
          m_renderedFrames(renderedFrames) {
      }

      void handleInput(Flint::IWindow &window) override {
        window.pollEvents([](const Flint::AppEvent &) {
          // Application-specific event handling.
        });
      }

      void update(float deltaTime) override {
        (void)deltaTime;
      }

      void render(Flint::GPURenderer &renderer, Flint::IWindow &window) override {
        (void)renderer;

        if (m_validate && ++m_renderedFrames >= 3) {
          window.close();
        }
      }

    private:
      bool m_validate;
      int &m_renderedFrames;
  };

  class ExampleApplication final : public Flint::Application {
    public:
      explicit ExampleApplication(const Flint::FlintConfig &config, bool validate)
        : Application(config),
          m_validate(validate) {
      }

      bool validationPassed() const {
        return m_renderedFrames >= 3;
      }

    protected:
      std::unique_ptr<Flint::State> createInitialState() override {
        return std::make_unique<ExampleState>(m_validate, m_renderedFrames);
      }

      void onInit() override {
        getRenderer().setClearColor({213, 81, 40});

        FLINT_APP_INFO("Hello, Flint!");
      }

    private:
      bool m_validate;
      int  m_renderedFrames = 0;
  };
}

int main(int argc, char **argv) {
  const bool validate = argc > 1 && std::string_view(argv[1]) == "--validate";

  Flint::FlintConfig config;

  config.app.appName = "HelloFlint";
  config.app.appVersion = "0.1.0";
  config.app.appIdentifier = "com.example.hello-flint";

  config.app.windowTitle = "Hello, Flint!";
  config.app.width = 1280;
  config.app.height = 720;
  config.app.resizable = true;
  config.app.assetRoot = "assets";

  if (validate) {
    config.engine.enableAudio = false;
    config.engine.enableGamepads = false;
    config.engine.enableHaptics = false;
    config.engine.enableAssetHotReload = false;
  }

  ExampleApplication app(config, validate);

  app.run();

  return validate && !app.validationPassed() ? 1 : 0;
}

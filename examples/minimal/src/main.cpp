#include <memory>

#include <flint/core/application.h>

namespace {
  class ExampleState final : public Flint::State {
    public:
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
        (void)window;
      }
  };

  class ExampleApplication final : public Flint::Application {
    public:
      explicit ExampleApplication(const Flint::FlintConfig &config)
        : Application(config) {
      }

    protected:
      std::unique_ptr<Flint::State> createInitialState() override {
        return std::make_unique<ExampleState>();
      }

      void onInit() override {
        getRenderer().setClearColor({213, 81, 40});

        FLINT_APP_INFO("Hello, Flint!");
      }
  };
}

int main() {
  Flint::FlintConfig config;

  config.app.appName = "HelloFlint";
  config.app.appVersion = "0.1.0";
  config.app.appIdentifier = "com.example.hello-flint";

  config.app.windowTitle = "Hello, Flint!";
  config.app.width = 1280;
  config.app.height = 720;
  config.app.resizable = true;
  config.app.assetRoot = "assets";

  ExampleApplication app(config);

  app.run();

  return 0;
}

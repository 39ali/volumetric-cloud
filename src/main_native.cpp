#include "flyCamera.h"
#include "inputManager.h"
#include "renderer.h"
#include "timer.h"
#include "webGPUContext.h"
#include <GLFW/glfw3.h>
#include <iostream>

#ifdef EMSCRIPTEN
#include <emscripten/emscripten.h>
#endif

uint32_t width = 1280;
uint32_t height = 720;
Timer timer{};
GLFWwindow *window;
InputManager input;
FlyCamera camera(45.0f, width / (float)height, 0.1f, 100.0f);
Renderer *renderer;
bool isCamMode = false;
void loop() {

  double dt = timer.tick();

  if (input.isKeyPressedOnce(GLFW_KEY_LEFT_SHIFT)) {
    std::cout << "pressed" << std::endl;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    isCamMode = true;
  } else if (input.isKeyReleased(GLFW_KEY_LEFT_SHIFT)) {
    std::cout << "released" << std::endl;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    isCamMode = false;
  }

  if (isCamMode)
    camera.update(input, dt);

  glm::mat4 view = camera.getViewMatrix();
  glm::mat4 proj = camera.getProjectionMatrix();
  renderer->render(view, proj);

  if (input.isKeyPressed(GLFW_KEY_ESCAPE)) {
    glfwSetWindowShouldClose(window, true);
  }

  // double dx = 0;
  // double dy = 0;
  // input.getMouseDelta(dx, dy);
  // // std::cout << dx << dy << std::endl;

  input.update();
}

int main() {
  if (!glfwInit()) {
    return 0;
  }
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  window = glfwCreateWindow(width, height, "WebGPU Clouds", nullptr, nullptr);
  float xscale, yscale;
  glfwGetWindowContentScale(window, &xscale, &yscale);

  // #ifdef EMSCRIPTEN
  //   glfwSetMouseButtonCallback(
  //       window, [](GLFWwindow *window, int button, int action, int mods) {
  //         if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
  //           // This is now a "User Gesture" context
  //           glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  //         }
  //       });

  // #else
  //   glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  // #endif

  // Example Toggle Logic

  input.init(window);
  renderer = new Renderer{window, width, height, xscale, yscale};

#ifdef EMSCRIPTEN
  emscripten_set_main_loop(loop, 0, false);
#else
  while (!glfwWindowShouldClose(window)) {
    loop();
    glfwPollEvents();
  }
  glfwTerminate();
#endif

  return 0;
}

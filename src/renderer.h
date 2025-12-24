#pragma once
#define GLFW_INCLUDE_NONE
#include "webGPUContext.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
class Renderer {
public:
  Renderer(GLFWwindow *window, uint32_t width, uint32_t height, float xscale,
           float yscale);
  void render(glm::mat4 &camView, glm::mat4 &camProjection);

  void initGui(GLFWwindow *window);
  void renderGui(wgpu::CommandEncoder &encoder, wgpu::TextureView &view);

private:
  WebGPUContext ctx;
  wgpu::Buffer vertexBuffer;
  wgpu::RenderPipeline pipeline;

  wgpu::Buffer cameraBuffer;
  wgpu::BindGroup cameraBindGroup;
};
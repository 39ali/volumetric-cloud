#include "renderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_wgpu.h"

struct Vertex {
  float position[2];
  float color[3];
};

Vertex vertices[] = {{{0.0f, 0.5f}, {1.0f, 0.0f, 0.0f}},
                     {{-0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
                     {{0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}}};

struct CameraUBO {
  glm::mat4 view;
  glm::mat4 projection;
};

Renderer::Renderer(GLFWwindow *window, uint32_t width, uint32_t height,
                   float xscale, float yscale)
    : ctx(WebGPUContext(window, width, height, xscale, yscale)) {

  initGui(window);

  const auto vertexDesc = wgpu::BufferDescriptor{
      .label = "Vertex Buffer",
      .usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst,
      .size = sizeof(vertices)};
  vertexBuffer = ctx.device.CreateBuffer(&vertexDesc);

  ctx.queue.WriteBuffer(vertexBuffer, 0, vertices, sizeof(vertices));

  const char *shaderWGSL = R"(
struct VertexInput {
    @location(0) position : vec2<f32>,
    @location(1) color : vec3<f32>,
};

struct VertexOutput {
    @builtin(position) position : vec4<f32>,
    @location(0) color : vec3<f32>,
};


struct CameraUniform {
    view : mat4x4<f32>,
    projection : mat4x4<f32>,
};

@group(0) @binding(0)
var<uniform> camera : CameraUniform;

@vertex
fn vs_main(input: VertexInput) -> VertexOutput {
    var output: VertexOutput;
   
    output.position = camera.projection * camera.view* vec4<f32>(input.position,0.0, 1.0);
    output.color = input.color;
    return output;
}

@fragment
fn fs_main(input: VertexOutput) -> @location(0) vec4<f32> {
    return vec4<f32>(input.color, 1.0);
}
)";

  wgpu::ShaderSourceWGSL wgslDesc{};
  wgslDesc.code = shaderWGSL;

  wgpu::ShaderModuleDescriptor shaderDesc = wgpu::ShaderModuleDescriptor{
      .nextInChain = &wgslDesc, .label = "Triangle Shader"};

  wgpu::ShaderModule shaderModule = ctx.device.CreateShaderModule(&shaderDesc);

  wgpu::VertexAttribute vertexAttributes[2] = {
      // position
      {.nextInChain = nullptr,
       .format = wgpu::VertexFormat::Float32x2,
       .offset = 0,
       .shaderLocation = 0},

      // color
      {.nextInChain = nullptr,
       .format = wgpu::VertexFormat::Float32x3,
       .offset = 2 * sizeof(float),
       .shaderLocation = 1}};

  wgpu::VertexBufferLayout vertexBufferLayout = {
      .stepMode = wgpu::VertexStepMode::Vertex,
      .arrayStride = sizeof(Vertex),
      .attributeCount = 2,
      .attributes = vertexAttributes};

  wgpu::RenderPipelineDescriptor pipelineDesc{};
  pipelineDesc.label = "Triangle Pipeline";
  pipelineDesc.vertex.module = shaderModule;
  pipelineDesc.vertex.entryPoint = "vs_main";
  pipelineDesc.vertex.bufferCount = 1;
  pipelineDesc.vertex.buffers = &vertexBufferLayout;

  wgpu::BindGroupLayoutEntry uboEntry{};
  uboEntry.binding = 0;
  uboEntry.visibility = wgpu::ShaderStage::Vertex;
  uboEntry.buffer.type = wgpu::BufferBindingType::Uniform;

  wgpu::BindGroupLayoutDescriptor layoutDesc{};
  layoutDesc.entryCount = 1;
  layoutDesc.entries = &uboEntry;

  wgpu::BindGroupLayout cameraBindGroupLayout =
      ctx.device.CreateBindGroupLayout(&layoutDesc);

  const wgpu::PipelineLayoutDescriptor pipelineLayout = {
      .bindGroupLayoutCount = 1, .bindGroupLayouts = &cameraBindGroupLayout};

  pipelineDesc.layout = ctx.device.CreatePipelineLayout(&pipelineLayout);

  wgpu::ColorTargetState colorTarget = {.format = ctx.backbufferFormat};
  const wgpu::FragmentState fragment = {.module = shaderModule,
                                        .entryPoint = "fs_main",
                                        .targetCount = 1,
                                        .targets = &colorTarget};
  pipelineDesc.fragment = &fragment;

  pipelineDesc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;

  pipeline = ctx.device.CreateRenderPipeline(&pipelineDesc);

  // Allocate uniform buffer
  wgpu::BufferDescriptor uboDesc{};
  uboDesc.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
  uboDesc.size = sizeof(CameraUBO);

  cameraBuffer = ctx.device.CreateBuffer(&uboDesc);
  wgpu::BindGroupEntry entry{};
  entry.binding = 0;
  entry.buffer = cameraBuffer;
  entry.offset = 0;
  entry.size = sizeof(CameraUBO);

  wgpu::BindGroupDescriptor bindGroupDesc{};
  bindGroupDesc.layout = cameraBindGroupLayout;
  bindGroupDesc.entryCount = 1;
  bindGroupDesc.entries = &entry;

  cameraBindGroup = ctx.device.CreateBindGroup(&bindGroupDesc);
}

void Renderer::render(glm::mat4 &camView, glm::mat4 &camProjection) {
  //

  CameraUBO ubo{};
  ubo.view = camView;

  ubo.projection = camProjection;

  ctx.queue.WriteBuffer(cameraBuffer, 0, &ubo, sizeof(ubo));

  wgpu::SurfaceTexture surfaceTexture;
  ctx.surface.GetCurrentTexture(&surfaceTexture);
  wgpu::TextureView view = surfaceTexture.texture.CreateView();

  wgpu::CommandEncoder encoder = ctx.device.CreateCommandEncoder();

  wgpu::RenderPassColorAttachment colorAttachment{.view = view,
                                                  .loadOp = wgpu::LoadOp::Clear,
                                                  .storeOp =
                                                      wgpu::StoreOp::Store,
                                                  .clearValue = wgpu::Color{
                                                      0.0, // R
                                                      1.0, // G
                                                      0.0, // B
                                                      1.0  // A
                                                  }};

  wgpu::RenderPassDescriptor passDesc{.colorAttachmentCount = 1,
                                      .colorAttachments = &colorAttachment};

  wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&passDesc);
  pass.SetPipeline(pipeline);
  pass.SetBindGroup(0, cameraBindGroup);
  pass.SetVertexBuffer(0, vertexBuffer);
  pass.Draw(3);
  pass.End();

  // gui pass
  renderGui(encoder, view);

  wgpu::CommandBuffer cmd = encoder.Finish();
  ctx.queue.Submit(1, &cmd);

#ifndef EMSCRIPTEN
  ctx.surface.Present();
  ctx.instance.ProcessEvents();
#endif
}

void Renderer::initGui(GLFWwindow *window) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForOther(window, true);

  // Setup Renderer Backend (WebGPU)
  ImGui_ImplWGPU_InitInfo init_info;
  init_info.Device = ctx.device.Get();
  init_info.NumFramesInFlight = 3;
  init_info.RenderTargetFormat =
      static_cast<WGPUTextureFormat>(ctx.backbufferFormat);
  init_info.DepthStencilFormat = WGPUTextureFormat_Undefined;

  ImGui_ImplWGPU_Init(&init_info);
}
void Renderer::renderGui(wgpu::CommandEncoder &encoder,
                         wgpu::TextureView &view) {

  wgpu::RenderPassColorAttachment colorAttachment{.view = view,
                                                  .loadOp = wgpu::LoadOp::Load,
                                                  .storeOp =
                                                      wgpu::StoreOp::Store,
                                                  .clearValue = wgpu::Color{
                                                      0.0, // R
                                                      1.0, // G
                                                      0.0, // B
                                                      1.0  // A
                                                  }};
  wgpu::RenderPassDescriptor passDesc{.colorAttachmentCount = 1,
                                      .colorAttachments = &colorAttachment};
  wgpu::RenderPassEncoder guiPasss = encoder.BeginRenderPass(&passDesc);
  // Start the ImGui frame
  ImGui_ImplWGPU_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  // Your UI code
  ImGui::Begin("Settings");
  ImGui::Text("Application average %.3f ms/frame",
              1000.0f / ImGui::GetIO().Framerate);
  ImGui::End();

  // Render ImGui
  ImGui::Render();

  ImGui_ImplWGPU_RenderDrawData(ImGui::GetDrawData(), guiPasss.Get());

  guiPasss.End();
}

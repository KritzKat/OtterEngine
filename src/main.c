#define SDL_MAIN_USE_CALLBACKS

#define DEFAULT_WIDTH 960
#define DEFAULT_HEIGHT 540

#include "stdio.h"
#include "stdint-gcc.h"

#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"

SDL_Window* window;
SDL_GPUDevice* device;
SDL_GPUShader* vertexShader;
SDL_GPUShader* fragmentShader;

// the vertex input layout
struct Vertex
{
    float x, y, z;      //vec3 position
    float r, g, b, a;   //vec4 color
};

static struct Vertex vertices[] = {
    {0.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},     // top vertex
    {-0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},   // bottom left vertex
    {0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f}     // Bottom right vertex,
};

//Main Function Override
SDL_AppResult SDL_AppInit(void **appstate, int argc, char** argv)
{
    //Create our window & GPU device context
    window = SDL_CreateWindow("Window", DEFAULT_WIDTH, DEFAULT_HEIGHT, SDL_WINDOW_RESIZABLE);

    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
    SDL_ClaimWindowForGPUDevice(device, window);

    InitializeShaders();

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{

    //Initialize Command Buffer for this iteration
    //Reminder: The command buffer is what is sent to make the GPU do things.
    //MEMORY LEAK WARNING: Command buffer MUST be ALWAYS SUBMITTED, otherwise out of control Memory Leak!
    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device);

    //The swapchain texture is the buffer currently not being drawn by the GPU. This is to safely and efficiently update graphics.
    SDL_GPUTexture* swapchainTexture;
    uint32_t width, height;
    SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window, &swapchainTexture, &width, &height);
    //kill the frame if no swapchain tex
    if(swapchainTexture == NULL)
    {
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return SDL_APP_CONTINUE;
    }
    

    //Set the Color Target Info,
    //This is what is the struct that defines what is drawn to the screen, including base color
    SDL_GPUColorTargetInfo colorTargetInfo = {0};
    colorTargetInfo.clear_color = (SDL_FColor){25/255.0f, 255/255.0f, 240/255.0f, 255/255.0f};
    colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
    colorTargetInfo.texture = swapchainTexture;

    //Create our buffers;
    //This is EXPENSIVE, so be sure to only make what we need, try and allocate enough space the first time!
    SDL_GPUBufferCreateInfo bufferInfo = {0};
    bufferInfo.size = sizeof(vertices);
    bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    SDL_GPUBuffer* vertexBuffer = SDL_CreateGPUBuffer(device, &bufferInfo);

    //Buffer used for uploading to the GPU;
    SDL_GPUTransferBufferCreateInfo transferInfo = {0};
    transferInfo.size = sizeof(vertices);
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    SDL_GPUTransferBuffer* uploadBuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

    //Map this new pointer to the location of the Transfer Buffer & memcpy
    struct Vertex* data = (struct Vertex*)SDL_MapGPUTransferBuffer(device, uploadBuffer, false);
    memcpy(data, vertices, sizeof(vertices));
    

    //Unmap ptr
    SDL_UnmapGPUTransferBuffer(device, uploadBuffer);

    SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);

    //Dude, where's my data?
    SDL_GPUTransferBufferLocation location = {0};
    location.transfer_buffer = uploadBuffer;
    location.offset = 0;

    //Where's it goin?
    SDL_GPUBufferRegion region = {0};
    region.buffer = vertexBuffer;
    region.size = sizeof(vertices);
    region.offset = 0;

    //Upload to GPU
    SDL_UploadtoGPUBuffer(copyPass, &location, &region, true);

    SDL_EndGPUCopyPass(copyPass);

    //Begin our first Render Pass
    SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer, &colorTargetInfo, 1, NULL);

    //End render Pass
    SDL_EndGPURenderPass(renderPass);

    //Submit Command Buffer to the GPU for drawing.
    SDL_SubmitGPUCommandBuffer(commandBuffer);

    SDL_ReleaseGPUBuffer(device, vertexBuffer);
    SDL_ReleaseGPUTransferBuffer(device, uploadBuffer);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event *event)
{
    if(event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
    {
        return SDL_APP_SUCCESS;
    }
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    SDL_DestroyGPUDevice(device);
    SDL_DestroyWindow(window);
}
#include "ParticleSystem.h"

using namespace Mandrill;

ParticleSystem::ParticleSystem(const std::shared_ptr<Device> &pDevice, const std::shared_ptr<Camera> &pCamera, float cubeSize, uint32_t particleCount)
    : mpDevice(pDevice), mCubeSize(cubeSize), mParticleCount(particleCount)
{
    mpParticleBuffer = mpDevice->createBuffer(2 * mParticleCount * sizeof(Particle),
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    mpDensityField = mpDevice->createImage(
        320, 180, 128,
        1,
        VK_SAMPLE_COUNT_1_BIT,
        VK_FORMAT_R32_UINT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    mpDensityField->createImageView(VK_IMAGE_ASPECT_COLOR_BIT);
    mpDensityFieldTexture = mpDevice->createTextureFromImage(mpDensityField, false);

    // Create the compute pipeline that advances the simulation
    std::vector<ShaderDesc> computeShaderDesc;
    computeShaderDesc.emplace_back("NBodySim/shaders/ComputeShader.comp", "main", VK_SHADER_STAGE_COMPUTE_BIT);
    auto pComputeShader = pDevice->createShader(computeShaderDesc);
    mpComputePipeline = pDevice->createComputePipeline(pComputeShader, ComputePipelineDesc());

    pComputeShader->setResource("camera", pCamera->getUniformBuffer());
    pComputeShader->setResource("Particles", mpParticleBuffer);
    pComputeShader->setResource("densityField", mpDensityField);

    setupParticles();
}

void ParticleSystem::setupParticles()
{
    std::vector<Particle> particles(mParticleCount);

    float bounds = std::max(0.0f, 0.5f * mCubeSize);

    for (auto &particle: particles)
    {
        glm::vec3 pos(glm::mix(-bounds, bounds, Helpers::random()),
                      glm::mix(-bounds, bounds, Helpers::random()),
                      glm::mix(-bounds, bounds, Helpers::random()));

        particle.position = glm::vec4(pos, randomStarMass());
        particle.velocity = glm::vec4(0.0f);
    }

    mpParticleBuffer->copyFromHost(particles.data(), particles.size() * sizeof(Particle));
    mpParticleBuffer->copyFromHost(particles.data(), particles.size() * sizeof(Particle), particles.size() * sizeof(Particle));
    mReadBufIndex = 0;
}

float ParticleSystem::randomStarMass()
{
    constexpr float pi = 3.14159265358979323846;
    constexpr float mu = -1.5;     // Median 0.22 solar masses
    constexpr float sigma = 1.15;  // Spread

    float mass = 0.0;
    do {
        float u1 = Helpers::random();
        float u2 = Helpers::random();

        float z = std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * pi * u2);

        mass = std::exp(mu + sigma * z);
    } while (mass < 0.08 || mass > 100.0);

    return mass;
}

void ParticleSystem::dispatch(VkCommandBuffer cmd, float delta) const
{

    // A previous frame that is still in flight may be reading the particles, so the simulation has to wait for it
    // before overwriting them
    Helpers::bufferBarrier(cmd, mpParticleBuffer->getBuffer(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    Helpers::imageBarrier(cmd, mpDensityField->getImage(),
                          VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                          VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

    VkClearColorValue zero = { .uint32 = { 0, 0, 0, 0 } };
    VkImageSubresourceRange range = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(cmd, mpDensityField->getImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1, &range);

    Helpers::imageBarrier(cmd, mpDensityField->getImage(),
                          VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                          VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);

    // TODO wait for shader to finish reading from mpDensityField
    // TODO reset the density field to prepare

    // Advance the simulation. Dispatches cannot be recorded inside a pass, so this happens before it begins.
    mpComputePipeline->bind(cmd);

    ComputePushConstant computePushConstant = {
        .delta = delta,
        .cubeSize = mCubeSize,
        .particleCount = mParticleCount,
        .readBuf = mReadBufIndex,
        .writeBuf = !mReadBufIndex,
    };
    vkCmdPushConstants(cmd, mpComputePipeline->getLayout(), VK_SHADER_STAGE_COMPUTE_BIT, 0,
                       sizeof computePushConstant, &computePushConstant);

    auto pShader = mpComputePipeline->getShader();
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, 0);
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, 1);

    // The dispatch is given in particles, the pipeline turns it into workgroups using the local size of the shader
    mpComputePipeline->dispatch(cmd, mParticleCount);

    // TODO wait for compute shader to finish writing mpDensityField
    // Let the vertex shader see what the compute shader just wrote
    Helpers::imageBarrier(cmd, mpDensityField->getImage(),
                           VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                           VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                           VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    Helpers::bufferBarrier(cmd, mpParticleBuffer->getBuffer(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

}

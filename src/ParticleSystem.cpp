#include "ParticleSystem.h"

using namespace Mandrill;

ParticleSystem::ParticleSystem(const std::shared_ptr<Device> &pDevice, float cubeSize, uint32_t maxParticleCount, uint32_t particleCount)
    : mpDevice(pDevice), mCubeSize(cubeSize), mMaxParticleCount(maxParticleCount), mParticleCount(particleCount)
{
    mpParticleBuffer = mpDevice->createBuffer(2 * maxParticleCount * sizeof(Particle),
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    const int textureSize = 128;

    auto createDensityChannel = [&](std::shared_ptr<Image> &outImage, std::shared_ptr<Texture> &outTexture) {
        outImage = mpDevice->createImage(
            textureSize, textureSize, textureSize,
            1,
            VK_SAMPLE_COUNT_1_BIT,
            VK_FORMAT_R32_UINT,
            VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
        );
        outImage->createImageView(VK_IMAGE_ASPECT_COLOR_BIT);
        outTexture = mpDevice->createTextureFromImage(outImage, false);
    };

    createDensityChannel(mpDensityRed, mpDensityTextureRed);
    createDensityChannel(mpDensityGreen, mpDensityTextureGreen);
    createDensityChannel(mpDensityBlue, mpDensityTextureBlue);

    // Create the compute pipeline that advances the simulation
    std::vector<ShaderDesc> computeShaderDesc;
    computeShaderDesc.emplace_back("NBodySim/shaders/ComputeShader.comp", "main", VK_SHADER_STAGE_COMPUTE_BIT);
    auto pComputeShader = pDevice->createShader(computeShaderDesc);
    mpComputePipeline = pDevice->createComputePipeline(pComputeShader, ComputePipelineDesc());

    pComputeShader->setResource("Particles", mpParticleBuffer);

    pComputeShader->setResource("densityR", mpDensityRed);
    pComputeShader->setResource("densityG", mpDensityGreen);
    pComputeShader->setResource("densityB", mpDensityBlue);

    setupParticles(particleCount);
}

void ParticleSystem::setupParticles(uint32_t particleCount)
{
    mParticleCount = particleCount;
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
    // initial transition of images to general format,
    // needed because if paused dispatch never runs,
    // and thus never transitions the image layout
    VkCommandBuffer cmd = Helpers::cmdBegin(mpDevice);
    dispatch(cmd, 0.0f, false);
    Helpers::cmdEnd(mpDevice, cmd);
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

void ParticleSystem::dispatch(VkCommandBuffer cmd, float delta, bool paused) const
{
    if (paused) return;
    std::array<std::shared_ptr<Image>, 3> densityImages = {
        mpDensityRed, mpDensityGreen, mpDensityBlue
    };

    Helpers::bufferBarrier(cmd, mpParticleBuffer->getBuffer(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    VkClearColorValue zero = { .uint32 = { 0, 0, 0, 0 } };
    VkImageSubresourceRange range = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

    for (const auto &img : densityImages)
    {
        Helpers::imageBarrier(cmd, img->getImage(),
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                              VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        vkCmdClearColorImage(cmd, img->getImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1, &range);

        Helpers::imageBarrier(cmd, img->getImage(),
                              VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
    }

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
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, 1);

    mpComputePipeline->dispatch(cmd, mParticleCount);

    for (const auto &img : densityImages)
    {
        Helpers::imageBarrier(cmd, img->getImage(),
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                              VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    }

    Helpers::bufferBarrier(cmd, mpParticleBuffer->getBuffer(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
}

#pragma once

#include "Mandrill.h"
#include "Particle.h"
#include "Texture.h"

class ParticleSystem {
public:
    static constexpr uint32_t kDefaultParticleCount = 32;

    struct ComputePushConstant {
        float delta;
        float cubeSize;
        uint32_t particleCount;
        uint32_t readBuf;
        uint32_t writeBuf;
    };

    ParticleSystem(const std::shared_ptr<Mandrill::Device> &pDevice,
                   float cubeSize,
                   uint32_t maxParticleCount,
                   uint32_t particleCount);

    void setupParticles(uint32_t particleCount);
    static float randomStarMass();
    void advanceBuffer(bool paused){ if (!paused) { mReadBufIndex = !mReadBufIndex; } }
    void dispatch(VkCommandBuffer cmd, float delta, bool paused) const;

    std::shared_ptr<Mandrill::Buffer> getBuffer() const { return mpParticleBuffer; }
    std::shared_ptr<Mandrill::ComputePipeline> getComputePipeline() const { return mpComputePipeline; }
    uint32_t getRenderBufIndex() const { return !mReadBufIndex; }

    float getCubeSize() const { return mCubeSize; }
    uint32_t getParticleCount() const { return mParticleCount; }

    std::shared_ptr<Mandrill::Image> getDensityRed() const { return mpDensityRed; }
    std::shared_ptr<Mandrill::Image> getDensityGreen() const { return mpDensityGreen; }
    std::shared_ptr<Mandrill::Image> getDensityBlue() const { return mpDensityBlue; }

private:
    std::shared_ptr<Mandrill::Device> mpDevice;
    std::shared_ptr<Mandrill::Buffer> mpParticleBuffer;

    std::shared_ptr<Mandrill::Image> mpDensityRed;
    std::shared_ptr<Mandrill::Image> mpDensityGreen;
    std::shared_ptr<Mandrill::Image> mpDensityBlue;

    std::shared_ptr<Mandrill::Texture> mpDensityTextureRed;
    std::shared_ptr<Mandrill::Texture> mpDensityTextureGreen;
    std::shared_ptr<Mandrill::Texture> mpDensityTextureBlue;

    std::shared_ptr<Mandrill::ComputePipeline> mpComputePipeline;

    float mCubeSize;
    float mParticleRadius;
    uint32_t mMaxParticleCount;
    uint32_t mParticleCount;
    uint32_t mReadBufIndex = 0;
};

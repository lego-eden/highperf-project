#pragma once

#include "Mandrill.h"
#include "Particle.h"
#include "Texture.h"

class ParticleSystem {
public:
    static constexpr uint32_t kDefaultParticleCount = 32;

    struct ComputePushConstant {
        float delta;
        float mass;
        uint32_t particleCount;
        uint32_t readBuf;
        uint32_t writeBuf;
    };

    ParticleSystem(const std::shared_ptr<Mandrill::Device> &pDevice,
                   const std::shared_ptr<Mandrill::Camera> &pCamera,
                   float cubeSize = 1.0f,
                   uint32_t particleCount = kDefaultParticleCount,
                   float particleRadius = 0.025f);

    void setupParticles();
    void advanceBuffer(){ mReadBufIndex = !mReadBufIndex; }
    void dispatch(VkCommandBuffer cmd, float delta, float mass) const;

    std::shared_ptr<Mandrill::Buffer> getBuffer() const { return mpParticleBuffer; }
    std::shared_ptr<Mandrill::ComputePipeline> getComputePipeline() const { return mpComputePipeline; }
    uint32_t getParticleCount() const { return mParticleCount; }
    uint32_t getRenderBufIndex() const { return !mReadBufIndex; }

    float getCubeSize() const { return mCubeSize; }

    std::shared_ptr<Mandrill::Texture> getDensityTexture() const { return mpDensityFieldTexture; }
    std::shared_ptr<Mandrill::Image> getDensityField() const { return mpDensityField; }

private:
    std::shared_ptr<Mandrill::Device> mpDevice;
    std::shared_ptr<Mandrill::Buffer> mpParticleBuffer;
    std::shared_ptr<Mandrill::Image> mpDensityField;
    std::shared_ptr<Mandrill::Texture> mpDensityFieldTexture;
    std::shared_ptr<Mandrill::ComputePipeline> mpComputePipeline;

    float mCubeSize;
    uint32_t mParticleCount;
    float mParticleRadius;
    uint32_t mReadBufIndex = 0;
};

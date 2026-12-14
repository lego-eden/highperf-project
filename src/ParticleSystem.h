#pragma once

#include "Mandrill.h"
#include "Particle.h"

class ParticleSystem {
public:
    static constexpr uint32_t kDefaultParticleCount = 32;

    ParticleSystem(const std::shared_ptr<Mandrill::Device> &pDevice,
                   float cubeSize = 1.0f,
                   uint32_t particleCount = kDefaultParticleCount,
                   float particleRadius = 0.025f);

    void setupParticles();

    std::shared_ptr<Mandrill::Buffer> getBuffer() const
    {
        return mpParticleBuffer;
    }
    uint32_t getParticleCount() const
    {
        return mParticleCount;
    }
    float getCubeSize() const
    {
        return mCubeSize;
    }

private:
    std::shared_ptr<Mandrill::Device> mpDevice;
    std::shared_ptr<Mandrill::Buffer> mpParticleBuffer;

    float mCubeSize;
    uint32_t mParticleCount;
    float mParticleRadius;
};

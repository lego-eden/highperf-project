#include "ParticleSystem.h"

using namespace Mandrill;

ParticleSystem::ParticleSystem(const std::shared_ptr<Device> &pDevice, float cubeSize, uint32_t particleCount, float particleRadius)
    : mpDevice(pDevice), mCubeSize(cubeSize), mParticleCount(particleCount), mParticleRadius(particleRadius)
{
    mpParticleBuffer = mpDevice->createBuffer(mParticleCount * sizeof(Particle),
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    setupParticles();
}

void ParticleSystem::setupParticles()
{
    std::vector<Particle> particles(mParticleCount);

    float bounds = std::max(0.0f, 0.5f * mCubeSize - mParticleRadius);

    for (auto &particle: particles)
    {
        glm::vec3 pos(glm::mix(-bounds, bounds, Helpers::random()),
                      glm::mix(-bounds, bounds, Helpers::random()),
                      glm::mix(-bounds, bounds, Helpers::random()));

        particle.position = glm::vec4(pos, mParticleRadius);
        particle.velocity = glm::vec4(0.0f);
    }

    mpParticleBuffer->copyFromHost(particles.data(), particles.size() * sizeof(Particle));
}

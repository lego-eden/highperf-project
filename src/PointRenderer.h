#pragma once

#include "Mandrill.h"

class PointRenderer
{
public:
    struct PushConstant {
        float pointSize;
        uint32_t particleCount;
        uint32_t readBuf;
    };

    PointRenderer(const std::shared_ptr<Mandrill::Device>& pDevice,
                  const std::shared_ptr<Mandrill::Pass>& pPass,
                  const std::shared_ptr<Mandrill::Camera>& pCamera,
                  const std::shared_ptr<Mandrill::Buffer>& pParticleBuffer);

    void draw(VkCommandBuffer cmd,
              uint32_t particleCount,
              uint32_t readBuf,
              float pointSize) const;

    std::shared_ptr<Mandrill::Pipeline> getPipeline() const { return mpPipeline; }

private:
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
};
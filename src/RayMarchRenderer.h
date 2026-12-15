#pragma once

#include "Mandrill.h"

class RayMarchRenderer {
public:
    struct RenderPushConstant {
        uint32_t readBuf;
    };

    RayMarchRenderer(const std::shared_ptr<Mandrill::Device> &pDevice,
                     const std::shared_ptr<Mandrill::Pass> &pPass,
                     const std::shared_ptr<Mandrill::Camera> &pCamera,
                     const std::shared_ptr<Mandrill::Buffer> &pParticleBuffer);

    void draw(VkCommandBuffer cmd, uint32_t readBuf) const;

    std::shared_ptr<Mandrill::Pipeline> getPipeline() const { return mpPipeline; }

private:
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
};

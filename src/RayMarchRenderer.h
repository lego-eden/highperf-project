#pragma once

#include "Mandrill.h"

class RayMarchRenderer {
public:
    RayMarchRenderer(const std::shared_ptr<Mandrill::Device> &pDevice,
                     const std::shared_ptr<Mandrill::Pass> &pPass,
                     const std::shared_ptr<Mandrill::Camera> &pCamera,
                     const std::shared_ptr<Mandrill::Buffer> &pParticleBuffer);

    void draw(VkCommandBuffer cmd) const;

private:
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
};

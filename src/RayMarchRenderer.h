#pragma once

#include "Mandrill.h"

class RayMarchRenderer {
public:
    struct RenderPushConstant {
        float cubeSize;
        float gain;
        uint32_t stepCount;
    };

    RayMarchRenderer(const std::shared_ptr<Mandrill::Device> &pDevice,
                     const std::shared_ptr<Mandrill::Pass> &pPass,
                     const std::shared_ptr<Mandrill::Camera> &pCamera,
                     const std::shared_ptr<Mandrill::Image> &pDensityRed,
                     const std::shared_ptr<Mandrill::Image> &pDensityGreen,
                     const std::shared_ptr<Mandrill::Image> &pDensityBlue,
                     float cubeSize);

    void draw(VkCommandBuffer cmd, float gain, uint32_t stepCount) const;

    std::shared_ptr<Mandrill::Pipeline> getPipeline() const { return mpPipeline; }

private:
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
    float mCubeSize;
};

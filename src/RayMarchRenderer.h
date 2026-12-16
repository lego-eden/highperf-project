#pragma once

#include "Mandrill.h"

class RayMarchRenderer {
public:
    struct RenderPushConstant {
        float cubeSize;
    };

    RayMarchRenderer(const std::shared_ptr<Mandrill::Device> &pDevice,
                     const std::shared_ptr<Mandrill::Pass> &pPass,
                     const std::shared_ptr<Mandrill::Camera> &pCamera,
                     const std::shared_ptr<Mandrill::Image> &pDensityField,
                     float cubeSize);

    void draw(VkCommandBuffer cmd) const;

    std::shared_ptr<Mandrill::Pipeline> getPipeline() const { return mpPipeline; }

private:
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
    float mCubeSize;
};

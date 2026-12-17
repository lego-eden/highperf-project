#include "RayMarchRenderer.h"

using namespace Mandrill;

RayMarchRenderer::RayMarchRenderer(const std::shared_ptr<Device> &pDevice,
                                   const std::shared_ptr<Pass> &pPass,
                                   const std::shared_ptr<Camera> &pCamera,
                                   const std::shared_ptr<Image> &pDensityRed,
                                   const std::shared_ptr<Image> &pDensityGreen,
                                   const std::shared_ptr<Image> &pDensityBlue,
                                   float cubeSize)
{
    std::vector<VkVertexInputBindingDescription> emptyBindings;
    std::vector<VkVertexInputAttributeDescription> emptyAttributes;
    PipelineDesc desc(emptyBindings, emptyAttributes);
    desc.depthTestEnable = VK_FALSE;
    desc.depthWriteEnable = VK_FALSE;

    std::vector<ShaderDesc> shaderDesc;
    shaderDesc.emplace_back("NBodySim/shaders/Fullscreen.vert", "main", VK_SHADER_STAGE_VERTEX_BIT);
    shaderDesc.emplace_back("NBodySim/shaders/RayMarcher.frag", "main", VK_SHADER_STAGE_FRAGMENT_BIT);
    auto pShader = pDevice->createShader(shaderDesc);

    mpPipeline = pDevice->createPipeline(pPass, pShader, desc);
    pShader->setResource("camera", pCamera->getUniformBuffer());
    pShader->setResource("densityR", pDensityRed);
    pShader->setResource("densityG", pDensityGreen);
    pShader->setResource("densityB", pDensityBlue);

    mCubeSize = cubeSize;
}

void RayMarchRenderer::draw(VkCommandBuffer cmd, float gain, uint32_t stepCount) const
{
    mpPipeline->bind(cmd);
    vkCmdSetCullMode(cmd, VK_CULL_MODE_NONE);

    RenderPushConstant pushConstant = {
        .cubeSize = mCubeSize,
        .gain = gain,
        .stepCount = stepCount
    };
    vkCmdPushConstants(cmd, mpPipeline->getLayout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(pushConstant), &pushConstant);

    auto pShader = mpPipeline->getShader();
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 1);

    vkCmdDraw(cmd, 3, 1, 0, 0);
}

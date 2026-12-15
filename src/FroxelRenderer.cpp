#include "FroxelRenderer.h"

using namespace Mandrill;

FroxelRenderer::FroxelRenderer(const std::shared_ptr<Device> &pDevice,
                               const std::shared_ptr<Pass> &pPass,
                               const std::shared_ptr<Camera> &pCamera,
                               const std::shared_ptr<Image> &pDensityField)
{
    std::vector<VkVertexInputBindingDescription> emptyBindings;
    std::vector<VkVertexInputAttributeDescription> emptyAttributes;
    PipelineDesc desc(emptyBindings, emptyAttributes);
    desc.depthTestEnable = VK_FALSE;
    desc.depthWriteEnable = VK_FALSE;

    std::vector<ShaderDesc> shaderDesc;
    shaderDesc.emplace_back("NBodySim/shaders/Fullscreen.vert", "main", VK_SHADER_STAGE_VERTEX_BIT);
    shaderDesc.emplace_back("NBodySim/shaders/Froxel.frag", "main", VK_SHADER_STAGE_FRAGMENT_BIT);
    auto pShader = pDevice->createShader(shaderDesc);

    mpPipeline = pDevice->createPipeline(pPass, pShader, desc);
    pShader->setResource("densityField", pDensityField);
    pShader->setResource("camera", pCamera->getUniformBuffer());
}

void FroxelRenderer::draw(VkCommandBuffer cmd) const
{
    mpPipeline->bind(cmd);
    vkCmdSetCullMode(cmd, VK_CULL_MODE_NONE);

    auto pShader = mpPipeline->getShader();
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);

    vkCmdDraw(cmd, 3, 1, 0, 0);
}
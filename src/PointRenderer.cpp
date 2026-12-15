#include "PointRenderer.h"

using namespace Mandrill;

PointRenderer::PointRenderer(const std::shared_ptr<Device> &pDevice,
                             const std::shared_ptr<Pass> &pPass,
                             const std::shared_ptr<Camera> &pCamera,
                             const std::shared_ptr<Buffer> &pParticleBuffer)
{
    // The particles are read from the storage buffer by vertex index, so there is no vertex input to describe
    std::vector<VkVertexInputBindingDescription> emptyBindings;
    std::vector<VkVertexInputAttributeDescription> emptyAttributes;

    // Additive blending so dense clusters and stars over gas accumulate naturally
    std::vector<VkPipelineColorBlendAttachmentState> blendStates = {
        {
            {
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
            }
        }
    };

    PipelineDesc desc(emptyBindings, emptyAttributes, blendStates);
    desc.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    desc.depthTestEnable = VK_FALSE;
    desc.depthWriteEnable = VK_FALSE;

    // Create the graphics pipeline that draws the particles as point sprites
    std::vector<ShaderDesc> shaderDesc;
    shaderDesc.emplace_back("NBodySim/shaders/Points.vert", "main", VK_SHADER_STAGE_VERTEX_BIT);
    shaderDesc.emplace_back("NBodySim/shaders/Points.frag", "main", VK_SHADER_STAGE_FRAGMENT_BIT);
    auto pShader = pDevice->createShader(shaderDesc);

    pShader->setResource("camera", pCamera->getUniformBuffer());
    pShader->setResource("Particles", pParticleBuffer);

    mpPipeline = pDevice->createPipeline(pPass, pShader, desc);
}

void PointRenderer::draw(VkCommandBuffer cmd, uint32_t particleCount, uint32_t readBuf, float pointSize) const
{
    mpPipeline->bind(cmd);

    PushConstant pointPushConstant = {.pointSize = pointSize, .particleCount = particleCount, .readBuf = readBuf,};
    vkCmdPushConstants(cmd, mpPipeline->getLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pointPushConstant), &pointPushConstant);

    auto pShader = mpPipeline->getShader();
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
    pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 1);

    vkCmdDraw(cmd, particleCount, 1, 0, 0);
}

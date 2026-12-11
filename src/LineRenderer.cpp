#include "LineRenderer.h"

using namespace Mandrill;

    LineRenderer::LineRenderer(const std::shared_ptr<Device> &pDevice, const std::shared_ptr<Pass> &pPass, const std::shared_ptr<Camera> &pCamera)
         : mpDevice(pDevice)
    {
        std::vector<VkVertexInputBindingDescription> emptyBindings;
        std::vector<VkVertexInputAttributeDescription> emptyAttributes;

        std::vector<VkPipelineColorBlendAttachmentState> blendStates = {{{
            .blendEnable = VK_TRUE,
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
            .alphaBlendOp = VK_BLEND_OP_ADD,
            .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                              VK_COLOR_COMPONENT_A_BIT,
        }}};

        PipelineDesc pipelineDesc(emptyBindings, emptyAttributes, blendStates);
        pipelineDesc.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        pipelineDesc.depthTestEnable = VK_TRUE;
        pipelineDesc.depthWriteEnable = VK_TRUE;

        std::vector<ShaderDesc> shaderDesc;
        shaderDesc.emplace_back("NBodySim/shaders/Lines.vert", "main", VK_SHADER_STAGE_VERTEX_BIT);
        shaderDesc.emplace_back("NBodySim/shaders/Lines.frag", "main", VK_SHADER_STAGE_FRAGMENT_BIT);
        auto pShader = mpDevice->createShader(shaderDesc);

        mpPipeline = mpDevice->createPipeline(pPass, pShader, pipelineDesc);
        pShader->setResource("camera", pCamera->getUniformBuffer());
    }

    void LineRenderer::addLine(const glm::vec3& a, const glm::vec3& b, const glm::vec4& color)
    {
        mVertices.push_back({glm::vec4(a, 1.0f), color});
        mVertices.push_back({glm::vec4(b, 1.0f), color});
    }

    void LineRenderer::addBox(const glm::vec3& min, const glm::vec3& max, const glm::vec4& color,
                const glm::mat4& transform)
    {
        auto point = [&](float x, float y, float z) {
            return glm::vec3(transform * glm::vec4(x, y, z, 1.0f));
        };

        glm::vec3 c000 = point(min.x, min.y, min.z);
        glm::vec3 c100 = point(max.x, min.y, min.z);
        glm::vec3 c010 = point(min.x, max.y, min.z);
        glm::vec3 c110 = point(max.x, max.y, min.z);
        glm::vec3 c001 = point(min.x, min.y, max.z);
        glm::vec3 c101 = point(max.x, min.y, max.z);
        glm::vec3 c011 = point(min.x, max.y, max.z);
        glm::vec3 c111 = point(max.x, max.y, max.z);

        // Bottom face
        addLine(c000, c100, color);
        addLine(c100, c101, color);
        addLine(c101, c001, color);
        addLine(c001, c000, color);

        // Top face
        addLine(c010, c110, color);
        addLine(c110, c111, color);
        addLine(c111, c011, color);
        addLine(c011, c010, color);

        // Vertical edges
        addLine(c000, c010, color);
        addLine(c100, c110, color);
        addLine(c101, c111, color);
        addLine(c001, c011, color);
    }

    void LineRenderer::upload()
    {
        mVertexCount = static_cast<uint32_t>(mVertices.size());
        if (mVertexCount == 0) {
            return;
        }

        size_t size = mVertexCount * sizeof(LineVertex);
        mpBuffer = mpDevice->createBuffer(size,
                                          VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        mpBuffer->copyFromHost(mVertices.data(), size);

        mpPipeline->getShader()->setResource("Lines", mpBuffer);

        // Clear CPU memory
        mVertices.clear();
        mVertices.shrink_to_fit();
    }

    void LineRenderer::draw(VkCommandBuffer cmd) const
    {
        if (!mpBuffer || mVertexCount == 0) {
            return;
        }
        mpPipeline->bind(cmd);
        auto pShader = mpPipeline->getShader();
        pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        pShader->bindResources(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 1);
        vkCmdDraw(cmd, mVertexCount, 1, 0, 0);
    }
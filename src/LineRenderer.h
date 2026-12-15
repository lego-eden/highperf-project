#pragma once

#include "Mandrill.h"

class LineRenderer {
public:
    struct LineVertex {
        glm::vec4 position;
        glm::vec4 color;
    };

    LineRenderer(const std::shared_ptr<Mandrill::Device> &pDevice,
                 const std::shared_ptr<Mandrill::Pass> &pPass,
                 const std::shared_ptr<Mandrill::Camera> &pCamera);

    void addLine(const glm::vec3 &a, const glm::vec3 &b, const glm::vec4 &color);

    void addBox(const glm::vec3 &min, const glm::vec3 &max, const glm::vec4 &color, const glm::mat4 &transform = glm::mat4(1.0f));

    void upload();

    void draw(VkCommandBuffer cmd) const;

    std::shared_ptr<Mandrill::Pipeline> getPipeline() const { return mpPipeline; }

private:
    std::shared_ptr<Mandrill::Device> mpDevice;
    std::shared_ptr<Mandrill::Pipeline> mpPipeline;
    std::shared_ptr<Mandrill::Buffer> mpBuffer;

    std::vector<LineVertex> mVertices;
    uint32_t mVertexCount = 0;
};

#include "FroxelRenderer.h"
#include "Mandrill.h"

#include "LineRenderer.h"
#include "RayMarchRenderer.h"

#include "ParticleSystem.h"
#include "Particle.h"
#include "PointRenderer.h"

using namespace Mandrill;

class NBodySim : public App {
public:
    static constexpr float kCubeSize = 2.0f;
    static constexpr uint32_t kMaxParticleCount = 48 * 1024;

    NBodySim() : App("N-Body Sim", 1280, 720)
    {
        // Create a Vulkan instance and device
        mpDevice = std::make_shared<Device>(mpWindow);

        // Create a swapchain
        mpSwapchain = mpDevice->createSwapchain();

        // Create a pass with 1 color attachment, depth attachment and multisampling
        uint32_t colorAttachmentCount = 1;
        bool depthAttachment = true;
        mpPass = mpDevice->createPass(mpSwapchain->getExtent(),
                                      mpSwapchain->getImageFormat(),
                                      colorAttachmentCount,
                                      depthAttachment,
                                      mpDevice->getSampleCount());

        // Setup camera
        mpCamera = mpDevice->createCamera();
        mpCamera->setPosition(glm::vec3(3.0f, 0.0f, 0.0f));
        mpCamera->setTarget(glm::vec3(0.0f, 0.0f, 0.0f));
        mpCamera->setFov(60.0f);
        mpCamera->setAspectRatio(mpSwapchain->getAspectRatio());
        mpCamera->setMoveSpeed(0.5f);

        // Setup particles
        mpParticles = std::make_unique<ParticleSystem>(mpDevice, kCubeSize, kMaxParticleCount, mParticleKiloCount * 1024);

        // Setup unit box
        mpLines = std::make_unique<LineRenderer>(mpDevice, mpPass, mpCamera);
        mpLines->addBox(glm::vec3(-0.5f * kCubeSize), glm::vec3(0.5f * kCubeSize), glm::vec4(1.0f));
        mpLines->upload();

        // Setup points
        mpPoints = std::make_unique<PointRenderer>(mpDevice, mpPass, mpCamera, mpParticles->getBuffer());

        // Setup ray marcher
        mpRayMarcher = std::make_unique<RayMarchRenderer>(mpDevice,
                                                          mpPass,
                                                          mpCamera,
                                                          mpParticles->getDensityRed(),
                                                          mpParticles->getDensityGreen(),
                                                          mpParticles->getDensityBlue(),
                                                          kCubeSize);

        // Setup froxel
        //mpFroxelRenderer = std::make_unique<FroxelRenderer>(mpDevice, mpPass, mpCamera, mpParticles->getDensityField());

        // Initialize GUI
        App::createGUI(mpDevice, mpPass);
    }

    ~NBodySim()
    {
        App::destroyGUI(mpDevice);
    }

    void update(float delta) override
    {
        // Wait for GPU to finish rendering and using shared resources
        mpSwapchain->waitForFence();

        if (mAutoOrbit)
        {
            glm::vec3 pos = mpCamera->getPosition();
            float dist = glm::length(pos);

            glm::vec3 up(0.0f, 1.0f, 0.0f);
            glm::vec3 right = glm::normalize(glm::cross(mpCamera->getDirection(), up));
            pos += right * mOrbitSpeed * delta;

            if (!keyboardCapturedByGUI())
            {
                float zoomSpeed = 1.0f;
                if (glfwGetKey(mpWindow, GLFW_KEY_W) == GLFW_PRESS) dist -= zoomSpeed * delta;
                if (glfwGetKey(mpWindow, GLFW_KEY_S) == GLFW_PRESS) dist += zoomSpeed * delta;
                dist = glm::max(dist, 0.2f);
            }

            mpCamera->setPosition(glm::normalize(pos) * dist);
            mpCamera->setTarget(glm::vec3(0.0f));
            mpCamera->setUp(up);
            mpCamera->update();
        }
        else if (!keyboardCapturedByGUI() && !mouseCapturedByGUI())
        {
            mpCamera->update(mpWindow, delta, getCursorDelta());
        }

        mDelta = mPaused ? 0.0f : std::min(delta, 1.0f / 30.0f) * mTimeSpeed;
        mTime += mDelta;
        mpParticles->advanceBuffer(mPaused);
    }

    void render() override
    {
        // Check if camera matrix and attachments need to be updated
        if (mpSwapchain->recreated())
        {
            mpCamera->setAspectRatio(mpSwapchain->getAspectRatio());
            mpPass->update(mpSwapchain->getExtent());
        }

        // Acquire frame from swapchain and prepare rasterizer
        VkCommandBuffer cmd = mpSwapchain->acquireNextImage();

        mpParticles->dispatch(cmd, mDelta, mPaused);

        mpPass->begin(cmd, glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

        // Draw ray marcher
        mpRayMarcher->draw(cmd, mGain, mStepCount);

        // Draw froxel
        //mpFroxelRenderer->draw(cmd);

        // Draw points
        mpPoints->draw(cmd, mpParticles->getParticleCount(), mpParticles->getRenderBufIndex(), mPointSize);

        // Draw unit box
        if (mWireframe)
        {
            mpLines->draw(cmd);
        }

        // Draw GUI
        App::renderGUI(cmd);

        // Submit command buffer to rasterizer and present swapchain frame
        mpPass->end(cmd);
        mpSwapchain->present(cmd, mpPass->getOutput());
    }

    void appGUI(ImGuiContext *pContext) override
    {
        if (mShowGui)
        {
            ImGui::SetCurrentContext(pContext);
            ImGuiIO &io = ImGui::GetIO();

            // Render the base GUI, the menu bar with its subwindows
            App::baseGUI(mpDevice, mpSwapchain, getPipelines());

            // Here we can add app-specific GUI elements
            if (ImGui::Begin("N-Body Sim"))
            {
                ImGui::SeparatorText("Metrics");
                ImGui::Text("Time: %.1f Years", mTime);
                ImGui::Text("FPS: %.1f (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
                ImGui::Text("Particle Count: %d", mpParticles->getParticleCount());
                ImGui::SeparatorText("Controls");
                ImGui::Checkbox("Pause", &mPaused);
                ImGui::SameLine();
                ImGui::Checkbox("Wireframe", &mWireframe);
                ImGui::SliderFloat("Point Size", &mPointSize, 1.0f, 15.0f, "%.1f");
                ImGui::SliderFloat("Light Gain", &mGain, 0.0f, 0.3f, "%.3f");
                ImGui::SliderFloat("Time Speed", &mTimeSpeed, 1.0f, 2000.0f, "%.0f");
                ImGui::SliderInt("Particle Count", &mParticleKiloCount, 1, 48, "%d k");
                ImGui::SliderInt("Step Count", &mStepCount, 1, 512, "%d");

                if (ImGui::Button("Reset particles"))
                {
                    mpParticles->setupParticles(mParticleKiloCount * 1024);
                }

                ImGui::SeparatorText("Camera");
                ImGui::SliderFloat("Orbit Speed", &mOrbitSpeed, 0.0f, 1.0f, "%.3f");
                ImGui::Checkbox("Auto Orbit", &mAutoOrbit);
            }

            ImGui::End();
        }
    }

    void appKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods) override
    {
        // Invoke the base application's keyboard commands
        App::baseKeyCallback(window, key, scancode, action, mods, mpDevice, mpSwapchain, getPipelines());

        if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
        {
            mShowGui = !mShowGui;
        }

    }

    void appCursorPosCallback(GLFWwindow *pWindow, double xPos, double yPos) override
    {
        App::baseCursorPosCallback(pWindow, xPos, yPos);
    }

    void appMouseButtonCallback(GLFWwindow *pWindow, int button, int action, int mods) override
    {
        App::baseMouseButtonCallback(pWindow, button, action, mods, mpCamera);
    }

private:
    std::vector<std::shared_ptr<Pipeline> > getPipelines() const
    {
        return {mpRayMarcher->getPipeline(), mpLines->getPipeline(), mpParticles->getComputePipeline()};
    }

    std::shared_ptr<Device> mpDevice;
    std::shared_ptr<Swapchain> mpSwapchain;
    std::shared_ptr<Pass> mpPass;
    std::shared_ptr<Camera> mpCamera;

    std::unique_ptr<LineRenderer> mpLines;
    std::unique_ptr<PointRenderer> mpPoints;
    std::unique_ptr<ParticleSystem> mpParticles;
    std::unique_ptr<FroxelRenderer> mpFroxelRenderer;
    std::unique_ptr<RayMarchRenderer> mpRayMarcher;

    float mPointSize = 5.0f;

    float mGain = 0.05;
    bool mPaused = true;
    bool mWireframe = true;
    bool mAutoOrbit = false;
    bool mShowGui = true;
    float mOrbitSpeed = 0.3;
    float mTime = 0.0f;
    float mDelta = 0.0f;
    float mTimeSpeed = 500.0;
    int mParticleKiloCount = 16;
    int mStepCount = 128;
};

int main()
{
    NBodySim app = NBodySim();
    app.run();
    return 0;
}

#include "Launcher.h"
#include "../Engine.h"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <nfd.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <thread>
#include <cstring>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#endif

using json = nlohmann::json;
namespace fs = std::filesystem;

// JSON serialization for ProjectFeature enum
NLOHMANN_JSON_SERIALIZE_ENUM(ProjectFeature, {
    {ProjectFeature::Rendering3D, "rendering3d"},
    {ProjectFeature::Physics, "physics"},
    {ProjectFeature::Audio, "audio"},
    {ProjectFeature::Networking, "networking"},
    {ProjectFeature::VR, "vr"},
    {ProjectFeature::AR, "ar"},
    {ProjectFeature::Scripting, "scripting"},
    {ProjectFeature::Animation, "animation"}
})

// JSON serialization for Project struct
namespace nlohmann {
    template<>
    struct adl_serializer<Project> {
        static void to_json(json& j, const Project& p) {
            j = json{
                {"name", p.name},
                {"path", p.path},
                {"description", p.description},
                {"created_date", p.created_date},
                {"last_modified", p.last_modified},
                {"features", p.features},
                {"engine_version", p.engine_version}
            };
        }

        static void from_json(const json& j, Project& p) {
            j.at("name").get_to(p.name);
            j.at("path").get_to(p.path);
            j.at("description").get_to(p.description);
            j.at("created_date").get_to(p.created_date);
            j.at("last_modified").get_to(p.last_modified);
            if (j.contains("features")) {
                j.at("features").get_to(p.features);
            }
            if (j.contains("engine_version")) {
                j.at("engine_version").get_to(p.engine_version);
            } else {
                p.engine_version = "0.5.0";
            }
        }
    };
}

Launcher::Launcher()
    : m_window(nullptr)
    , m_selectedProject(-1)
    , m_showNewProjectDialog(false)
    , m_projectsBasePath(fs::current_path().string() + "/Projects")
    , m_selectedFeatures{false, false, false, false, false, false, false, false} // Initialize for 8 features
{
    std::cout << "Initializing Launcher..." << std::endl;
    
    // Create Projects directory if it doesn't exist
    try {
        fs::create_directories(m_projectsBasePath);
    } catch (const std::exception& e) {
        std::cerr << "Failed to create projects directory: " << e.what() << std::endl;
    }
    
    initWindow();
    initVulkan();
    initImGui();
    loadProjects();
}

Launcher::~Launcher() {
    cleanup();
}

void Launcher::initWindow() {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    m_window = glfwCreateWindow(1280, 720, "Kanae Game Engine Launcher", nullptr, nullptr);
    if (!m_window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow* window, int width, int height) {
        auto launcher = reinterpret_cast<Launcher*>(glfwGetWindowUserPointer(window));
        launcher->handleResize(width, height);
    });
}

void Launcher::initVulkan() {
    m_vulkanContext.initialize("Kanae Game Engine Launcher", m_window);
}

void Launcher::handleResize(int width, int height) {
    if (width == 0 || height == 0) {
        return;
    }

    vkDeviceWaitIdle(m_vulkanContext.getDevice());
    // Note: createSwapchain is private, so we can't call it directly
    // The VulkanContext should handle resize internally
}

void Launcher::initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(m_window, true);
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = m_vulkanContext.getInstance();
    init_info.PhysicalDevice = m_vulkanContext.getPhysicalDevice();
    init_info.Device = m_vulkanContext.getDevice();
    init_info.QueueFamily = m_vulkanContext.getGraphicsQueueFamily();
    init_info.Queue = m_vulkanContext.getGraphicsQueue();
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = m_vulkanContext.getDescriptorPool();
    init_info.MinImageCount = 2;
    init_info.ImageCount = m_vulkanContext.getSwapchainImageCount();
    init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.Allocator = nullptr;
    init_info.CheckVkResultFn = nullptr;

    if (!ImGui_ImplVulkan_Init(&init_info, m_vulkanContext.getRenderPass())) {
        throw std::runtime_error("Failed to initialize ImGui Vulkan implementation");
    }

    // Upload ImGui fonts
    VkCommandBuffer command_buffer = m_vulkanContext.getCurrentCommandBuffer();
    
    // We need a temporary command buffer for this, let's create one
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = m_vulkanContext.getGraphicsQueueFamily();
    poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;

    VkCommandPool tempPool;
    vkCreateCommandPool(m_vulkanContext.getDevice(), &poolInfo, nullptr, &tempPool);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = tempPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer tempCommandBuffer;
    vkAllocateCommandBuffers(m_vulkanContext.getDevice(), &allocInfo, &tempCommandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(tempCommandBuffer, &beginInfo);
    ImGui_ImplVulkan_CreateFontsTexture(tempCommandBuffer);
    vkEndCommandBuffer(tempCommandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &tempCommandBuffer;

    vkQueueSubmit(m_vulkanContext.getGraphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_vulkanContext.getGraphicsQueue());

    ImGui_ImplVulkan_DestroyFontUploadObjects();

    vkDestroyCommandPool(m_vulkanContext.getDevice(), tempPool, nullptr);
}

void Launcher::run() {
    std::cout << "Starting main loop..." << std::endl;
    
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();

        // Start ImGui frame
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Render launcher UI
        renderProjectList();
        renderProjectDetails();
        
        if (m_showNewProjectDialog) {
            renderNewProjectDialog();
        }

        // Render ImGui
        ImGui::Render();

        // Vulkan rendering
        if (m_vulkanContext.beginFrame()) {
            m_vulkanContext.beginRenderPass();
            
            // Render ImGui
            ImDrawData* draw_data = ImGui::GetDrawData();
            if (draw_data) {
                ImGui_ImplVulkan_RenderDrawData(draw_data, m_vulkanContext.getCurrentCommandBuffer());
            }
            
            m_vulkanContext.endRenderPass();
            m_vulkanContext.endFrame();
        }
    }

    vkDeviceWaitIdle(m_vulkanContext.getDevice());
    std::cout << "Main loop finished." << std::endl;
}

void Launcher::cleanup() {
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    m_vulkanContext.cleanup();

    if (m_window) {
        glfwDestroyWindow(m_window);
    }
    glfwTerminate();
}

void Launcher::loadProjects() {
    try {
        std::ifstream file("projects.json");
        if (file.is_open()) {
            nlohmann::json j;
            file >> j;
            m_projects = j.get<std::vector<Project>>();
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to load projects: " << e.what() << std::endl;
    }
}

void Launcher::saveProjects() {
    try {
        nlohmann::json j = m_projects;
        std::ofstream file("projects.json");
        file << j.dump(4);
    } catch (const std::exception& e) {
        std::cerr << "Failed to save projects: " << e.what() << std::endl;
    }
}

void Launcher::renderProjectList() {
    ImGui::Begin("Kanae Game Engine Launcher", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
    
    // Set window position and size to fill the screen
    ImGui::SetWindowPos(ImVec2(0, 0));
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y));
    
    // Get responsive measurements
    float scale = getScaleFactor();
    ImVec2 buttonSize = getResponsiveSize(120, 30);
    float spacing = getResponsiveSpacing();
    
    // Header with responsive font scaling
    ImGui::SetWindowFontScale(std::max(1.0f, scale));
    ImGui::Text("Kanae Game Engine");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "v0.2.0");
    ImGui::SetWindowFontScale(1.0f);
    
    ImGui::Separator();
    
    // Responsive toolbar
    if (ImGui::Button("New Project", buttonSize)) {
        m_showNewProjectDialog = true;
        m_newProject = Project();
        // Reset selected features
        for (int i = 0; i < 8; i++) {
            m_selectedFeatures[i] = false;
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Open Project", buttonSize)) {
        // TODO: Implement browse for existing project
    }
    
    ImGui::SameLine();
    ImGui::Text("Projects: %zu", m_projects.size());
    
    ImGui::Separator();
    
    // Responsive project grid
    ImVec2 cardSize = getResponsiveCardSize();
    int columns = getOptimalColumns(cardSize, spacing);
    
    for (size_t i = 0; i < m_projects.size(); i++) {
        if (i % columns != 0) {
            ImGui::SameLine();
        }
        
        renderProjectCard(m_projects[i], static_cast<int>(i));
    }
    
    ImGui::End();
}

void Launcher::renderProjectDetails() {
    // This function is now integrated into renderProjectCard
}

void Launcher::renderNewProjectDialog() {
    ImGuiIO& io = ImGui::GetIO();
    
    // Calculate responsive dialog size
    float scale = getScaleFactor();
    ImVec2 dialogSize = getResponsiveSize(600, 500);
    
    // Center the dialog on screen
    ImVec2 center = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(dialogSize, ImGuiCond_Always);
    
    ImGui::Begin("Create New Project", &m_showNewProjectDialog, ImGuiWindowFlags_NoResize);

    static char name[256] = "";
    static char description[1024] = "";
    static char customLocation[512] = "";
    static bool useCustomLocation = false;

    // Responsive button size
    ImVec2 buttonSize = getResponsiveSize(120, 30);
    ImVec2 smallButtonSize = getResponsiveSize(80, 25);
    float inputHeight = std::max(20.0f, 25.0f * scale);
    float multilineHeight = std::max(60.0f, 80.0f * scale);
    
    // Project Name
    ImGui::Text("Project Name:");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputText("##name", name, sizeof(name));
    
    ImGui::Spacing();
    
    // Project Description
    ImGui::Text("Description:");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextMultiline("##description", description, sizeof(description), ImVec2(-1, multilineHeight));
    
    ImGui::Spacing();
    
    // Project Location
    ImGui::Text("Project Location:");
    ImGui::Checkbox("Use custom location", &useCustomLocation);
    
    if (useCustomLocation) {
        ImGui::SetNextItemWidth(-buttonSize.x - ImGui::GetStyle().ItemSpacing.x);
        ImGui::InputText("##location", customLocation, sizeof(customLocation));
        ImGui::SameLine();
        if (ImGui::Button("Browse...", smallButtonSize)) {
            std::string selectedPath;
            if (selectProjectLocation(selectedPath)) {
                strncpy(customLocation, selectedPath.c_str(), sizeof(customLocation) - 1);
                customLocation[sizeof(customLocation) - 1] = '\0';
            }
        }
    } else {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", m_projectsBasePath.c_str());
    }
    
    ImGui::Spacing();
    
    // Features Selection
    ImGui::Text("Project Features:");
    ImGui::Separator();
    
    // Create responsive 2-column layout for features
    if (ImGui::BeginTable("Features", 2, ImGuiTableFlags_SizingStretchSame)) {
        for (int i = 0; i < 8; i++) {
            ImGui::TableNextColumn();
            std::string featureName = featureToString(static_cast<ProjectFeature>(i));
            ImGui::Checkbox(featureName.c_str(), &m_selectedFeatures[i]);
        }
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    
    // Buttons with responsive positioning
    bool canCreate = strlen(name) > 0;
    
    // Calculate button positioning
    float buttonAreaWidth = buttonSize.x * 2 + ImGui::GetStyle().ItemSpacing.x;
    float buttonStartX = (ImGui::GetWindowWidth() - buttonAreaWidth) * 0.5f;
    
    ImGui::SetCursorPosX(buttonStartX);
    
    if (!canCreate) {
        ImGui::BeginDisabled();
    }
    
    if (ImGui::Button("Create Project", buttonSize)) {
        if (strlen(name) > 0) {
            auto now = std::chrono::system_clock::now();
            auto now_c = std::chrono::system_clock::to_time_t(now);
            std::string timestamp = std::ctime(&now_c);
            timestamp.pop_back(); // Remove trailing newline

            m_newProject.name = name;
            m_newProject.description = description;
            m_newProject.created_date = timestamp;
            m_newProject.last_modified = timestamp;
            m_newProject.engine_version = "0.5.0";
            
            // Set project path
            if (useCustomLocation && strlen(customLocation) > 0) {
                m_newProject.path = std::string(customLocation) + "/" + name;
            } else {
                m_newProject.path = getProjectFullPath(m_newProject);
            }
            
            // Add selected features
            m_newProject.features.clear();
            for (int i = 0; i < 8; i++) {
                if (m_selectedFeatures[i]) {
                    m_newProject.features.push_back(static_cast<ProjectFeature>(i));
                }
            }

            createNewProject(m_newProject);
            m_showNewProjectDialog = false;
            
            // Clear form
            name[0] = '\0';
            description[0] = '\0';
            customLocation[0] = '\0';
            useCustomLocation = false;
            for (int i = 0; i < 8; i++) {
                m_selectedFeatures[i] = false;
            }
        }
    }
    
    if (!canCreate) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel", buttonSize)) {
        m_showNewProjectDialog = false;
        // Clear form
        name[0] = '\0';
        description[0] = '\0';
        customLocation[0] = '\0';
        useCustomLocation = false;
        for (int i = 0; i < 8; i++) {
            m_selectedFeatures[i] = false;
        }
    }

    ImGui::End();
}

std::string Launcher::getProjectFullPath(const Project& project) const {
    return std::filesystem::current_path().string() + "/Projects/" + project.name;
}

bool Launcher::createProjectDirectory(const Project& project) {
    std::string projectPath = getProjectFullPath(project);
    try {
        std::filesystem::create_directories(projectPath);
        std::filesystem::create_directories(projectPath + "/src");
        std::filesystem::create_directories(projectPath + "/assets");
        return true;
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Failed to create project directories: " << e.what() << std::endl;
        return false;
    }
}

void Launcher::createProjectFiles(const Project& project) {
    std::string projectPath = project.path;

    // Create project config file
    {
        nlohmann::json config;
        config["name"] = project.name;
        config["description"] = project.description;
        config["created_date"] = project.created_date;
        config["last_modified"] = project.last_modified;
        config["features"] = project.features;
        config["engine_version"] = project.engine_version;

        std::ofstream configFile(projectPath + "/project.json");
        configFile << config.dump(4);
    }

    // Create README.md
    {
        std::ofstream readmeFile(projectPath + "/README.md");
        readmeFile << "# " << project.name << "\n\n";
        readmeFile << project.description << "\n\n";
        readmeFile << "**Engine Version:** " << project.engine_version << "\n\n";
        readmeFile << "**Features:**\n";
        for (const auto& feature : project.features) {
            readmeFile << "- " << featureToString(feature) << "\n";
        }
        readmeFile << "\n";
        readmeFile << "**Created:** " << project.created_date << "\n";
        readmeFile << "**Last Modified:** " << project.last_modified << "\n";
    }

    // Create main.cpp starter file
    {
        std::ofstream mainFile(projectPath + "/src/main.cpp");
        mainFile << "#include \"../../CoreEngine/Engine.h\"\n";
        mainFile << "#include \"../../CoreEngine/Scene/Scene.h\"\n";
        mainFile << "\n";
        mainFile << "using namespace Kanae;\n";
        mainFile << "\n";
        mainFile << "int main() {\n";
        mainFile << "    try {\n";
        mainFile << "        Engine engine;\n";
        mainFile << "        engine.initialize(\"" << project.name << "\");\n";
        mainFile << "        \n";
        mainFile << "        // Your game code here\n";
        mainFile << "        \n";
        mainFile << "        engine.run();\n";
        mainFile << "        engine.cleanup();\n";
        mainFile << "        \n";
        mainFile << "        return 0;\n";
        mainFile << "    } catch (const std::exception& e) {\n";
        mainFile << "        std::cerr << \"Error: \" << e.what() << std::endl;\n";
        mainFile << "        return 1;\n";
        mainFile << "    }\n";
        mainFile << "}\n";
    }
}

void Launcher::createNewProject(const Project& project) {
    if (createProjectDirectory(project)) {
        createProjectFiles(project);
        m_projects.push_back(project);
        saveProjects();
    }
}

void Launcher::openProject(const Project& project) {
    std::cout << "Opening project: " << project.name << std::endl;
    std::cout << "Project path: " << project.path << std::endl;
    
    launchEditor(project);
}

void Launcher::renderProjectCard(const Project& project, int index) {
    ImVec2 cardSize = getResponsiveCardSize();
    ImVec2 cursorPos = ImGui::GetCursorPos();
    float scale = getScaleFactor();
    float padding = std::max(8.0f, 10.0f * scale);
    float spacing = getResponsiveSpacing();
    
    // Card background
    ImVec4 cardColor = (m_selectedProject == index) ? 
        ImVec4(0.3f, 0.3f, 0.8f, 0.8f) : ImVec4(0.2f, 0.2f, 0.2f, 0.8f);
    
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(cursorPos.x + ImGui::GetWindowPos().x, cursorPos.y + ImGui::GetWindowPos().y),
        ImVec2(cursorPos.x + ImGui::GetWindowPos().x + cardSize.x, cursorPos.y + ImGui::GetWindowPos().y + cardSize.y),
        ImGui::ColorConvertFloat4ToU32(cardColor),
        5.0f * scale
    );
    
    // Make the entire card clickable
    ImGui::InvisibleButton(("card_" + std::to_string(index)).c_str(), cardSize);
    bool isClicked = ImGui::IsItemClicked();
    bool isDoubleClicked = ImGui::IsItemClicked() && ImGui::IsMouseDoubleClicked(0);
    
    if (isClicked) {
        m_selectedProject = index;
    }
    
    if (isDoubleClicked) {
        openProject(project);
    }
    
    // Card content with responsive positioning
    ImVec2 textPos = ImVec2(cursorPos.x + padding, cursorPos.y + padding);
    ImGui::SetCursorPos(textPos);
    
    // Set responsive font scale for card content
    float cardFontScale = std::max(0.8f, std::min(1.2f, scale));
    ImGui::SetWindowFontScale(cardFontScale);
    
    // Project name
    ImGui::Text("%s", project.name.c_str());
    
    // Engine version
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "(v%s)", project.engine_version.c_str());
    
    // Description
    float lineHeight = ImGui::GetTextLineHeight();
    ImGui::SetCursorPos(ImVec2(textPos.x, textPos.y + lineHeight + padding * 0.5f));
    ImGui::PushTextWrapPos(cursorPos.x + cardSize.x - padding * 2);
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "%s", 
        project.description.empty() ? "No description" : project.description.c_str());
    ImGui::PopTextWrapPos();
    
    // Features
    ImGui::SetCursorPos(ImVec2(textPos.x, textPos.y + lineHeight * 3 + padding));
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Features:");
    for (size_t i = 0; i < project.features.size() && i < 3; i++) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 0.5f, 1.0f), "%s", featureToString(project.features[i]).c_str());
        if (i < project.features.size() - 1 && i < 2) {
            ImGui::SameLine();
            ImGui::Text(",");
        }
    }
    if (project.features.size() > 3) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "...");
    }
    
    // Last modified
    ImGui::SetCursorPos(ImVec2(textPos.x, textPos.y + lineHeight * 4.5f + padding * 1.5f));
    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Modified: %s", project.last_modified.c_str());
    
    // Reset font scale
    ImGui::SetWindowFontScale(1.0f);
    
    // Reset cursor position for next card
    ImGui::SetCursorPos(ImVec2(cursorPos.x, cursorPos.y + cardSize.y + spacing * 0.5f));
}

bool Launcher::selectProjectLocation(std::string& selectedPath) {
    nfdchar_t* outPath = nullptr;
    nfdresult_t result = NFD_PickFolder(nullptr, &outPath);
    
    if (result == NFD_OKAY) {
        selectedPath = std::string(outPath);
        free(outPath);
        return true;
    }
    
    return false;
}

std::string Launcher::featureToString(ProjectFeature feature) {
    switch (feature) {
        case ProjectFeature::Rendering3D: return "3D Rendering";
        case ProjectFeature::Physics: return "Physics";
        case ProjectFeature::Audio: return "Audio";
        case ProjectFeature::Networking: return "Networking";
        case ProjectFeature::VR: return "VR";
        case ProjectFeature::AR: return "AR";
        case ProjectFeature::Scripting: return "Scripting";
        case ProjectFeature::Animation: return "Animation";
        default: return "Unknown";
    }
}

void Launcher::launchEditor(const Project& project) {
    std::cout << "Launching editor for project: " << project.name << std::endl;
    
    // Transition from launcher to engine mode within the same window
    transitionToEngine(project);
}

void Launcher::transitionToEngine(const Project& project) {
    std::cout << "Transitioning to engine mode for project: " << project.name << std::endl;
    
    try {
        // Change window title to reflect the project
        glfwSetWindowTitle(m_window, (project.name + " - Kanae Engine").c_str());
        
        // Initialize the engine with the existing window
        Kanae::Engine engine;
        
        // Create a VulkanContext that uses the existing window
        auto vulkanContext = std::make_shared<Kanae::VulkanContext>();
        
        // Wait for device to be idle before cleanup
        vkDeviceWaitIdle(m_vulkanContext.getDevice());
        
        // Clean up launcher-specific ImGui resources first
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        
        // Clean up launcher's Vulkan context but preserve the window
        m_vulkanContext.cleanup();
        
        // Small delay to ensure cleanup is complete
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Initialize engine's VulkanContext with existing window
        vulkanContext->initialize(project.name, m_window);
        
        // Set up the engine with the new context
        engine.setVulkanContext(vulkanContext);
        engine.initializeComponents();
        
        std::cout << "Engine initialized successfully, starting main loop..." << std::endl;
        
        // Run the engine
        engine.run();
        
        std::cout << "Engine finished normally." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error during engine transition: " << e.what() << std::endl;
        // Try to restore launcher state or exit gracefully
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }
}

// Responsive UI helper functions
float Launcher::getScaleFactor() const {
    ImGuiIO& io = ImGui::GetIO();
    // Base scale factor on window width, with 1280 as reference
    float widthScale = io.DisplaySize.x / 1280.0f;
    float heightScale = io.DisplaySize.y / 720.0f;
    // Use the smaller scale to maintain aspect ratio
    return std::min(widthScale, heightScale);
}

ImVec2 Launcher::getResponsiveSize(float baseWidth, float baseHeight) const {
    float scale = getScaleFactor();
    // Clamp scale to reasonable bounds
    scale = std::max(0.7f, std::min(scale, 2.0f));
    return ImVec2(baseWidth * scale, baseHeight * scale);
}

float Launcher::getResponsiveSpacing() const {
    float scale = getScaleFactor();
    return std::max(10.0f, 20.0f * scale);
}

ImVec2 Launcher::getResponsiveCardSize() const {
    ImGuiIO& io = ImGui::GetIO();
    // Calculate responsive card size based on window dimensions
    float minCardWidth = 250.0f;
    float maxCardWidth = 350.0f;
    float minCardHeight = 120.0f;
    float maxCardHeight = 180.0f;
    
    float scale = getScaleFactor();
    float cardWidth = std::max(minCardWidth, std::min(maxCardWidth, 300.0f * scale));
    float cardHeight = std::max(minCardHeight, std::min(maxCardHeight, 150.0f * scale));
    
    return ImVec2(cardWidth, cardHeight);
}

int Launcher::getOptimalColumns(const ImVec2& cardSize, float spacing) const {
    ImGuiIO& io = ImGui::GetIO();
    float availableWidth = io.DisplaySize.x - 40; // Account for margins
    int columns = static_cast<int>(availableWidth / (cardSize.x + spacing));
    return std::max(1, std::min(columns, 6)); // Limit to 6 columns max
} 
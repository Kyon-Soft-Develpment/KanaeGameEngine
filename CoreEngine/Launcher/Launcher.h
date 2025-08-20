#pragma once

#include "../Graphics/VulkanContext.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

// Forward declaration to avoid circular include
namespace Kanae {
    class Engine;
}

enum class ProjectFeature {
    Rendering3D,
    Physics,
    Audio,
    Networking,
    VR,
    AR,
    Scripting,
    Animation
};

struct Project {
    std::string name;
    std::string path;
    std::string description;
    std::string created_date;
    std::string last_modified;
    std::vector<ProjectFeature> features;
    std::string engine_version;
};

class Launcher {
public:
    Launcher();
    ~Launcher();

    void run();

private:
    void initWindow();
    void initVulkan();
    void initImGui();
    void mainLoop();
    void cleanup();
    void handleResize(int width, int height);
    
    // Project management
    std::string getProjectFullPath(const Project& project) const;
    bool createProjectDirectory(const Project& project);
    void createProjectFiles(const Project& project);
    void createNewProject(const Project& project);
    void openProject(const Project& project);
    void loadProjects();
    void saveProjects();
    void renderProjectList();
    void renderProjectDetails();
    void renderNewProjectDialog();
    void renderProjectCard(const Project& project, int index);
    bool selectProjectLocation(std::string& selectedPath);
    std::string featureToString(ProjectFeature feature);
    void launchEditor(const Project& project);
    void transitionToEngine(const Project& project);
    
    // Responsive UI helpers
    float getScaleFactor() const;
    ImVec2 getResponsiveSize(float baseWidth, float baseHeight) const;
    float getResponsiveSpacing() const;
    ImVec2 getResponsiveCardSize() const;
    int getOptimalColumns(const ImVec2& cardSize, float spacing) const;

    GLFWwindow* m_window;
    Kanae::VulkanContext m_vulkanContext;
    std::vector<Project> m_projects;
    bool m_showNewProjectDialog;
    Project m_newProject;
    int m_selectedProject;
    std::string m_projectsBasePath;
    bool m_selectedFeatures[8];
}; 
#include "MeshComponent.h"
#include "../Entity.h"

namespace Kanae {

void MeshComponent::initialize() {
    // Component initialization
}

void MeshComponent::update(float deltaTime) {
    // Update logic if needed
}

void MeshComponent::render() {
    // Rendering will be handled by the renderer system
    // This is called by the renderer when it encounters this component
}

void MeshComponent::cleanup() {
    m_mesh.reset();
    m_material.reset();
}

void MeshComponent::setMesh(std::shared_ptr<Mesh> mesh) {
    m_mesh = mesh;
}

void MeshComponent::setMaterial(std::shared_ptr<Material> material) {
    m_material = material;
}

Mesh* MeshComponent::getMesh() const {
    return m_mesh.get();
}

Material* MeshComponent::getMaterial() const {
    return m_material.get();
}

} // namespace Kanae
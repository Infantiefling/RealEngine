#include "scene/Scene.h"
#include "raymath.h"
#include <cmath>
#include <stdexcept>

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error(#condition); } while (false)

int main()
{
    using namespace real;
    Scene scene;
    auto& root = scene.CreateEntity("Root");
    auto& child = scene.CreateEntity("Child");
    auto& leaf = scene.CreateEntity("Leaf");
    auto a = root.GetId();
    auto b = child.GetId();
    auto c = leaf.GetId();
    CHECK(a < b && b < c);
    root.SetTag("Group");
    CHECK(scene.FindByTag("Group") == std::vector<EntityId>{a});
    CHECK(scene.FindByName("Child") == std::vector<EntityId>{b});
    CHECK(root.HasComponent<TransformComponent>());
    CHECK(!root.RemoveComponent<TransformComponent>());
    CHECK(!root.HasComponent<CameraComponent>());
    bool missing = false;
    try { root.GetComponent<CameraComponent>(); }
    catch (const std::bad_optional_access&) { missing = true; }
    CHECK(missing);
    root.AddComponent<CameraComponent>().zoom = 4;
    CHECK(root.AddComponent<CameraComponent>().zoom == 4);
    CHECK(scene.SetParent(b, a) && scene.SetParent(c, b));
    CHECK(!scene.SetParent(a, c) && !scene.SetParent(b, b));
    CHECK(!scene.SetParent(c, 0) && !scene.SetParent(0, c));
    CHECK(scene.GetRootEntities() == std::vector<EntityId>{a});
    CHECK(scene.GetChildren(a) == std::vector<EntityId>{b});
    root.GetComponent<TransformComponent>() = {{10, 20}, 90, {2, 3}};
    child.GetComponent<TransformComponent>() = {{1, 2}, 90, {1, 1}};
    leaf.GetComponent<TransformComponent>().position = {2, 3};
    auto point = Vector2Transform({1, 0}, scene.GetWorldTransform(c).value());
    CHECK(std::abs(point.x + 5) < 0.001f && std::abs(point.y - 16) < 0.001f);
    Scene copy = scene;
    CHECK(copy.IsDescendantOf(c, a));
    CHECK(copy.FindEntity(a)->RemoveComponent<CameraComponent>());
    CHECK(root.HasComponent<CameraComponent>());
    CHECK(copy.RemoveParent(c) && !copy.IsDescendantOf(c, a));
    CHECK(scene.DestroyEntity(b) && !scene.FindEntity(c) && !scene.FindEntity(b));
    CHECK(copy.FindEntity(c));
    *copy.FindEntity(c) = *copy.FindEntity(b);
    CHECK(copy.FindEntity(c)->GetId() == c && !copy.GetParent(c));
    CHECK(copy.FindEntity(c)->GetName() == "Child");
    Scene assigned;
    auto previousId = assigned.CreateEntity().GetId();
    for (int index = 0; index < 8; ++index) previousId = assigned.CreateEntity().GetId();
    assigned = copy;
    CHECK(assigned.GetParent(b) == a && assigned.CreateEntity().GetId() > previousId);
    CHECK(scene.CreateEntity().GetId() > c);
    scene.Clear();
    CHECK(scene.GetEntities().empty() && scene.CreateEntity().GetId() > c + 1);
}
